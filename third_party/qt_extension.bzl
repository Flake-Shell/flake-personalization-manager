"""Module extension for system Qt6 libraries."""

def _qt6_repo_impl(rctx):
    rctx.symlink("/usr/include/qt6", "include/qt6")

    rctx.file("BUILD.bazel", """
load("@rules_cc//cc:defs.bzl", "cc_library")

package(default_visibility = ["//visibility:public"])

cc_library(
    name = "widgets",
    hdrs = glob([
        "include/qt6/**/*",
    ]),
    includes = [
        "include/qt6",
        "include/qt6/QtCore",
        "include/qt6/QtGui",
        "include/qt6/QtWidgets",
    ],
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
""")

_qt6_repo = repository_rule(
    implementation = _qt6_repo_impl,
    local = True,
)

def _qt6_extension_impl(mctx):
    _qt6_repo(name = "qt6")

qt6 = module_extension(
    implementation = _qt6_extension_impl,
)
