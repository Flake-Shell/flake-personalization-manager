"""Repository rule for system glib/gio libraries."""

def _glib_repo_impl(rctx):
    # Create symlinks to system headers
    rctx.symlink("/usr/include/glib-2.0", "include/glib-2.0")
    rctx.symlink("/usr/lib/glib-2.0/include", "include/glib-2.0-config")

    # Create BUILD file
    rctx.file("BUILD.bazel", """
load("@rules_cc//cc:defs.bzl", "cc_library")

package(default_visibility = ["//visibility:public"])

cc_library(
    name = "glib",
    hdrs = glob([
        "include/glib-2.0/**/*.h",
        "include/glib-2.0-config/**/*.h",
    ]),
    includes = [
        "include/glib-2.0",
        "include/glib-2.0-config",
    ],
    linkopts = ["-lglib-2.0"],
)

cc_library(
    name = "gio",
    deps = [":glib"],
    linkopts = ["-lgio-2.0"],
)
""")

glib_repo = repository_rule(
    implementation = _glib_repo_impl,
    local = True,
)
