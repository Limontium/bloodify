# Linux releases

Update VERSION, the installation examples and the matching `# Yummysic X.Y.Z` section in CHANGELOG.md. Include upgrade instructions and the package name in the notes. Merge the changes into main and create an annotated `vX.Y.Z` tag on that commit.

The Linux workflow checks the tag against VERSION and main, runs the test suite, and packages the same executable for the archive and Arch. It checks the build commit, licenses and SHA256SUMS before creating a draft release. Pull requests also build both packages and expose them as the Yummysic-release-x86_64 artifact.

Review the archive, package and notes in the draft. A maintainer publishes the release manually. If a draft already exists for a tag, inspect it before rerunning. The workflow never overwrites an existing release.
