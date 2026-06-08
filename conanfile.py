from conan import ConanFile
from conan.tools.cmake import CMakeToolchain, CMake, cmake_layout

class package(ConanFile):
    name = "package"
    version = "1.0.0"
    settings = "os", "arch", "compiler", "build_type"
    generators = "CMakeDeps"
    
    def requirements(self):
        self.requires("fmt/10.2.1")
        self.requires("spdlog/1.13.0")
        self.requires("imgui/1.91.8")
        self.requires("sdl/3.4.0")
        self.requires("asio/1.31.0")
        self.requires("nlohmann_json/3.12.0")

    def generate(self):
        tc = CMakeToolchain(self)
        tc.cache_variables["CMAKE_EXPORT_COMPILE_COMMANDS"] = True
        tc.generate()
    
    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()

    def layout(self):
        cmake_layout(self)

