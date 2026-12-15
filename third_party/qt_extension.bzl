"""Module extension for system Qt6 libraries."""

def _qt6_repo_impl(rctx):
    result = rctx.execute([
        "pkg-config",
        "--cflags-only-I",
        "Qt6Widgets",
        "Qt6Gui",
        "Qt6Core",
    ])
    if result.return_code != 0:
        fail("pkg-config failed for Qt6: %s" % result.stderr)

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
    name = "widgets",
    hdrs = glob(["include_*/**/*"]),
    includes = %s,
    defines = [
        "QT_CORE_LIB",
        "QT_GUI_LIB",
        "QT_WIDGETS_LIB",
        "QT_NO_KEYWORDS",
    ],
    linkopts = [
        "-lQt6Widgets",
        "-lQt6Gui",
        "-lQt6Core",
    ],
)
""" % repr(includes))

_qt6_repo = repository_rule(
    implementation = _qt6_repo_impl,
    local = True,
)

def _qt6_extension_impl(mctx):
    _qt6_repo(name = "qt6")

qt6 = module_extension(
    implementation = _qt6_extension_impl,
)
