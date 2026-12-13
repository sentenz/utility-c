package tests.policy

import rego.v1

is_conan if {
	is_array(input.requires)
}

# METADATA
# title: Conan dependency version pinning
# description: Ensure Conan dependencies are pinned to a specific version
# custom:
#   severity: medium
# entrypoint: true
deny_conan contains msg if {
	is_conan

	some requirement in input.requires
	parts := split(requirement, "/")
	# Conan lockfiles append a recipe revision and timestamp to the version.
	version := split(parts[1], "#")[0]

	not is_pinned_conan_version(version)
	msg := $"Dependency '${requirement}': pin to an exact Conan version (e.g. 1.2.3 or 20190702)."
}

is_pinned_conan_version(v) if {
	is_string(v)
	regex.match(`^(v?\d+\.\d+\.\d+|\d{8})$`, v)
}
