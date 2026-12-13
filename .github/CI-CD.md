# CI/CD workflows

The C utility library follows the shared Sentenz CI/CD conventions while
retaining its native GCC, CMake, Conan, GoogleTest and Doxygen toolchain.

## Continuous integration

| Workflow | Purpose |
| --- | --- |
| `c.yml` | Configure and build the debug, release and test presets; run CTest with ASan/UBSan and retain JUnit and gcovr XML reports. |
| `devcontainer.yml` | Build the C++ and Python development containers without publishing images. |
| `conftest.yml`, `regal.yml` | Enforce repository configuration policy and lint Rego. |
| `semgrep.yml`, `trufflehog.yml` | Scan source code and Git history. |
| `trivy.yml` | Scan filesystem, configuration and licenses; generate and scan CycloneDX and SPDX SBOMs. |
| `doxygen.yml` | Build the committed Doxyfile on PRs and publish documentation to GitHub Pages from main. |
| `semantic-release.yml`, `trivy-sbom-sigstore.yml` | Publish releases on main and sign both SBOM formats from native tag pushes. |
| `renovate.yml`, `dependabot-automerge.yml` | Maintain dependencies; approve only verified single-commit Dependabot patch PRs when auto-merge is enabled. |

The native build job uses Ubuntu 24.04, GCC and the existing CMake presets.
Conan 2.21.0 and gcovr 8.4 match the repository setup script. Conan installs
dependencies using the committed lockfile for all three presets because
Argon2 and uriparser are needed for ordinary library builds as well as tests.
The generated CMake toolchain is supplied before project configuration; the
existing in-project Conan helper is used only when no toolchain is supplied.
Tests run unprivileged with sanitizers enabled and fail if no tests are
discovered. Reports are retained for 30 days when generated.

## Configuration

- `RELEASE_TOKEN`: repository Actions secret containing a repository-scoped
  fine-grained PAT with Contents, Issues and Pull requests read/write access.
  The identity must be authorized to push release commits and tags. Configure
  this before merging the workflow. The built-in GITHUB_TOKEN suppresses
  downstream tag-push workflows.
- `RENOVATE_TOKEN`: repository-scoped maintenance credential. Renovate runs
  only on the default branch.
- `TRIVY_UPLOAD_SARIF` and `SEMGREP_UPLOAD_SARIF`: Actions variables. Public
  repositories upload by default unless the variable is false; private
  repositories require explicit true and code scanning availability. SARIF
  reports remain available as artifacts for 30 days.
- Enable GitHub Pages with GitHub Actions as the publishing source and
  configure the github-pages environment for main. Pull requests only build
  documentation; production deployments are serialized.
- Enable and require appropriate PR checks in branch protection before
  enabling Dependabot auto-merge. Minor and major updates require review.

## Continuous delivery

Semantic-Release runs on main using the existing unprefixed MAJOR.MINOR.PATCH
tag format. Generated release commits are excluded by a job condition instead
of [skip ci], which can suppress downstream tag-push workflows.

The native tag push triggers SBOM generation, vulnerability scanning,
keyless signing and verification using GitHub OIDC and public Sigstore.
The SBOM workflow waits approximately five minutes for release publication,
then retains signed artifacts if no release exists. For recovery, select
an existing release tag:

```bash
gh workflow run trivy-sbom-sigstore.yml --ref <tag>
```

The release assets are sbom.cdx.json, sbom.spdx.json and their adjacent
.sigstore.json bundles. These SBOMs describe the checked-out repository,
not the compiled libraries or container contents. Public Sigstore exposes
signing metadata; review confidentiality requirements before signing.

No binary distribution, Conan registry publishing, or deployment cluster
is introduced. Release execution is independent of CI jobs; require the
appropriate PR checks before merging.
