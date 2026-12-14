"""Module extension for system glib/gio libraries."""

def _glib_repo_impl(rctx):
    # Symlink the glib-2.0 include dir so gio/gio.h resolves correctly.
    rctx.symlink("/usr/include/glib-2.0", "glib-2.0")
    rctx.symlink("/usr/lib/glib-2.0/include", "glib-2.0-config")

    rctx.file("BUILD.bazel", """
load("@rules_cc//cc:defs.bzl", "cc_library")

package(default_visibility = ["//visibility:public"])

cc_library(
    name = "glib",
    hdrs = glob([
        "glib-2.0/**/*.h",
        "glib-2.0-config/**/*.h",
    ]),
    includes = [
        "glib-2.0",
        "glib-2.0-config",
    ],
    linkopts = ["-lglib-2.0", "-lgobject-2.0"],
)

cc_library(
    name = "gio",
    deps = [":glib"],
    linkopts = ["-lgio-2.0"],
)
""")

_glib_repo = repository_rule(
    implementation = _glib_repo_impl,
    local = True,
)

def _glib_extension_impl(mctx):
    _glib_repo(name = "glib")

glib = module_extension(
    implementation = _glib_extension_impl,
)
