"""Module extension for system glib/gio libraries."""

def _glib_repo_impl(rctx):
    result = rctx.execute([
        "pkg-config",
        "--cflags-only-I",
        "glib-2.0",
        "gio-2.0",
        "gobject-2.0",
    ])
    if result.return_code != 0:
        fail("pkg-config failed for glib/gio: %s" % result.stderr)

    include_paths = []
    seen_paths = {}
    for flag in result.stdout.replace("\n", " ").split(" "):
        if flag.startswith("-I") and len(flag) > 2:
            path = flag[2:]
            if path not in seen_paths:
                seen_paths[path] = True
                include_paths.append(path)

    includes = []
    for index, path in enumerate(include_paths):
        name = "include_%d" % index
        rctx.symlink(path, name)
        includes.append(name)

    rctx.file("BUILD.bazel", """
load("@rules_cc//cc:defs.bzl", "cc_library")

package(default_visibility = ["//visibility:public"])

cc_library(
    name = "glib",
    hdrs = glob(["include_*/**/*"]),
    includes = %s,
    linkopts = [
        "-lglib-2.0",
        "-lgobject-2.0",
        "-pthread",
    ],
)

cc_library(
    name = "gio",
    deps = [":glib"],
    linkopts = ["-lgio-2.0"],
)
""" % repr(includes))

_glib_repo = repository_rule(
    implementation = _glib_repo_impl,
    local = True,
)

def _glib_extension_impl(mctx):
    _glib_repo(name = "glib")

glib = module_extension(
    implementation = _glib_extension_impl,
)
