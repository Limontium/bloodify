use aes::cipher::{KeyIvInit, StreamCipher, StreamCipherSeek};
use librespot_core::{SpotifyId, util::solve_hash_cash};
pub fn run() {
    // name = hex, for the Blood tests
    let key: Vec<u8> = (0..32u8).map(|i| i.wrapping_mul(37).wrapping_add(11)).collect();
    let plain: Vec<u8> = (0..1000u32).map(|i| (i * i + 7 * i) as u8).collect();
    let mut s = shannon::Shannon::new(&key);
    for (n, len) in [(0u32, 3usize), (1, 1), (2, 64), (3, 257), (0xfffffffe, 1000)] {
        s.nonce_u32(n); let mut b = plain[..len].to_vec();
        // in uneven pieces, as headers and payloads are
        let cut = len.min(3); s.encrypt(&mut b[..cut]); s.encrypt(&mut b[cut..]);
        let mut mac = [0u8; 4]; s.finish(&mut mac);
        println!("shannon_{n}_{len} {} {}", hex::encode(b), hex::encode(mac));
    }
    use sha1::Digest;
    let mut all = sha1::Sha1::new();
    for klen in 1..40usize { let k = &plain[..klen]; let mut s = shannon::Shannon::new(k); for n in 0..50u32 { s.nonce_u32(n * 77777); let mut b = plain[n as usize..(n as usize * 13) % 900 + 50].to_vec(); s.encrypt(&mut b); let mut mac = [0u8; 16]; s.finish(&mut mac); all.update(&b); all.update(mac); } }
    println!("shannon_many {}", hex::encode(all.finalize()));
    let mut c = ctr::Ctr128BE::<aes::Aes128>::new(&crate::serve::KEY.into(), &[0x72, 0xe0, 0x67, 0xfb, 0xdd, 0xcb, 0xcf, 0x77, 0xeb, 0xe8, 0xbc, 0x64, 0x3f, 0x63, 0x0d, 0x93].into());
    let mut b = plain.clone(); c.apply_keystream(&mut b); println!("ctr {}", hex::encode(&b[..64])); println!("ctr_sha {}", hex::encode(sha1::Sha1::digest(&b)));
    for at in [167u64, 65536, 9_999_999, (1 << 33) + 5] { c.seek(at); let mut b = vec![0u8; 40]; c.apply_keystream(&mut b); println!("ctr_at_{at} {}", hex::encode(b)); }
    for x in ["5sWHDYs0csV6RS48xBl0tH", "4GNcXTGWmnZ3ySrqvol3o4", "0000000000000000000000", "7N42dgm5tFLK9N8MT7fHC7"] { println!("id {x} {}", SpotifyId::from_base62(x).map(|i| i.to_base16()).unwrap_or("bad".into())); }
    for (ctx, pre, len) in [(&b""[..], &b"\xab\xcd"[..], 10), (b"ctx", b"prefix", 16)] { let mut d = [0u8; 16]; solve_hash_cash(ctx, pre, len, &mut d).unwrap(); println!("hashcash {} {} {len} {}", hex::encode(ctx), hex::encode(pre), hex::encode(d)); }
    // the key schedule after a handshake
    let shared: Vec<u8> = plain[5..100].to_vec(); let packets = &plain[..700];
    use hmac::Mac; type H = hmac::Hmac<sha1::Sha1>;
    let mut data = vec![]; for i in 1u8..6 { let mut m = H::new_from_slice(&shared).unwrap(); m.update(packets); m.update(&[i]); data.extend(m.finalize().into_bytes()); }
    let mut m = H::new_from_slice(&data[..20]).unwrap(); m.update(packets); println!("keys {} {} {}", hex::encode(m.finalize().into_bytes()), hex::encode(&data[0x14..0x34]), hex::encode(&data[0x34..0x54]));
    // Diffie-Hellman with a fixed private key (95 bytes, little endian as librespot reads them)
    let prv = num_bigint::BigUint::from_bytes_le(&plain[1..96]); let pr = num_bigint::BigUint::parse_bytes(b"ffffffffffffffffc90fdaa22168c234c4c6628b80dc1cd129024e088a67cc74020bbea63b139b22514a08798e3404ddef9519b3cd3a431b302b0a6df25f14374fe1356d6d51c245e485b576625e7ec6f44c42e9a63a3620ffffffffffffffff", 16).unwrap();
    println!("dh_public {}", hex::encode(num_bigint::BigUint::from(2u8).modpow(&prv, &pr).to_bytes_be()));
    println!("dh_shared {}", hex::encode(num_bigint::BigUint::from_bytes_be(&plain[200..296]).modpow(&prv, &pr).to_bytes_be()));
    use rsa::pkcs8::DecodePrivateKey; let k = rsa::RsaPrivateKey::from_pkcs8_pem(include_str!("../key8.pem")).unwrap();
    println!("rsa_n {}", hex::encode(include_bytes!("../n.bin")));
    println!("rsa_sig {}", hex::encode(k.sign(rsa::Pkcs1v15Sign::new::<sha1::Sha1>(), &sha1::Sha1::digest(&plain[..96])).unwrap()));

    use librespot_protocol as p; use protobuf::Message;
    let mut m = p::keyexchange::ClientHello::new();
    let b = m.build_info.mut_or_insert_default(); b.set_product(p::keyexchange::Product::PRODUCT_CLIENT); b.product_flags.push(p::keyexchange::ProductFlags::PRODUCT_FLAG_NONE.into()); b.set_platform(p::keyexchange::Platform::PLATFORM_LINUX_X86_64); b.set_version(librespot_core::version::SPOTIFY_VERSION);
    m.cryptosuites_supported.push(p::keyexchange::Cryptosuite::CRYPTO_SUITE_SHANNON.into());
    let d = m.login_crypto_hello.mut_or_insert_default().diffie_hellman.mut_or_insert_default(); d.set_gc(plain[..96].to_vec()); d.set_server_keys_known(1);
    m.set_client_nonce(plain[..16].to_vec()); m.set_padding(vec![0x1e]);
    println!("msg_hello {}", hex::encode(m.write_to_bytes().unwrap()));
    let mut m = p::keyexchange::ClientResponsePlaintext::new(); m.login_crypto_response.mut_or_insert_default().diffie_hellman.mut_or_insert_default().set_hmac(plain[..20].to_vec()); m.pow_response.mut_or_insert_default(); m.crypto_response.mut_or_insert_default();
    println!("msg_answer {}", hex::encode(m.write_to_bytes().unwrap()));
    for (n, user, t) in [("token", "", 3), ("kept", "someone", 1)] {
        let mut m = p::authentication::ClientResponseEncrypted::new(); let l = m.login_credentials.mut_or_insert_default(); if !user.is_empty() { l.set_username(user.into()) } l.typ = Some(protobuf::EnumOrUnknown::from_i32(t)); l.set_auth_data(plain[..50].to_vec());
        let y = m.system_info.mut_or_insert_default(); y.set_cpu_family(p::authentication::CpuFamily::CPU_X86_64); y.set_os(p::authentication::Os::OS_LINUX); y.set_system_information_string("librespot-87687cb-bloodmus".into()); y.set_device_id("device".into());
        m.set_version_string(format!("librespot {}", librespot_core::version::SEMVER));
        println!("msg_login_{n} {}", hex::encode(m.write_to_bytes().unwrap()));
    }
    let mut m = p::clienttoken_http::ClientTokenRequest::new(); m.request_type = p::clienttoken_http::ClientTokenRequestType::REQUEST_CLIENT_DATA_REQUEST.into(); let c = m.mut_client_data(); c.client_version = librespot_core::version::spotify_semantic_version(); c.client_id = librespot_core::SessionConfig::default().client_id; let k = c.mut_connectivity_sdk_data(); k.device_id = "device".into(); let x = k.platform_specific_data.mut_or_insert_default().mut_desktop_linux();
    x.system_name = "Linux".into();
    x.system_release = "6.8.0".into();
    x.system_version = "24.04".into();
    x.hardware = "x86_64".into();
    println!("msg_client_token {}", hex::encode(m.write_to_bytes().unwrap()));
    let mut m = p::login5::LoginRequest::new(); let i = m.client_info.mut_or_insert_default(); i.client_id = librespot_core::SessionConfig::default().client_id; i.device_id = "device".into(); let q = m.mut_stored_credential(); q.username = "someone".into(); q.data = plain[..50].to_vec();
    println!("msg_login5 {}", hex::encode(m.write_to_bytes().unwrap()));
    crate::library::vectors();
}
