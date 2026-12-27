from conan import ConanFile
from conan.tools.build import can_run, check_min_cppstd
from conan.tools.cmake import CMake, cmake_layout


class VcpilotCliConan(ConanFile):
    name = "vcpilot-cli"
    version = "0.1.0"
    description = "Control monitors from the command line"
    license = "MIT"
    package_type = "application"
    settings = "os", "arch", "compiler", "build_type"
    generators = "CMakeDeps", "CMakeToolchain"
    exports_sources = "CMakeLists.txt", "LICENSE", "src/*", "tests/*"

    def requirements(self):
        self.requires("libvcpilot/0.1.0")

    def build_requirements(self):
        self.test_requires("catch2/3.8.1")

    def layout(self):
        cmake_layout(self)

    def validate(self):
        check_min_cppstd(self, 23)

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()
        if can_run(self):
            cmake.ctest(["--output-on-failure"])

    def package(self):
        CMake(self).install()
