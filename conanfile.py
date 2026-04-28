from conan import ConanFile
from conan.tools.cmake import CMake, cmake_layout
from conan.tools.files import copy, collect_libs, update_conandata
from conan.tools.scm import Git

required_conan_version = ">=1.64.0"


class OrionSynchronizationFramework(ConanFile):
    name = "Orion-Synchronization-Framework"
    url = "git@github.hexagon.com:geo-grd-rc/orion-synchronization-framework.git"
    settings = "os", "compiler", "build_type", "arch"
    description = "HxDR cloud synchronization framework"

    generators = "CMakeDeps", "CMakeToolchain"
    options = {
        "custom": [True, False],
        "enable_testing": [True, False],
        "enable_functional_tests" : [True, False],
        "shared": [True, False],
    }
    default_options = {
        "custom": False,
        "enable_testing": False,
        "enable_functional_tests": False,
        "shared": False,
        "gtest:build_gmock": False,
        "boost:shared": False,
    }

    additional_options = {
    }

    def set_version(self):
        if not self.version:
            git = Git(self, self.recipe_folder)
            # NOTE: running "git status" updates the index as a side effect and fixes "git describe --dirty" output
            git.run("status")
            try:
                self.version = git.run("describe --tags --dirty --broken")[:6]
            except:
                self.version = "0.0.1"

    def export(self):
        git = Git(self, self.recipe_folder)
        scm_url, scm_commit = git.get_url_and_commit()
        update_conandata(self, {"sources": {"commit": scm_commit, "url": scm_url}})

    def source(self):
        git = Git(self)
        sources = self.conan_data["sources"]
        git.clone(url=sources["url"], target=".")
        git.checkout(commit=sources["commit"])

    def layout(self):
        cmake_layout(self, build_folder="build/conan_build")

    def build_requirements(self):
        if self.options.enable_testing:
            self.test_requires("gtest/1.15.0")

    def configure(self):
        self.default_options.update(self.additional_options)

    def requirements(self):
            self.requires("boost/1.82.0", private=True)
            self.requires("nlohmann_json/3.11.3", private=True)
            self.requires("cryptopp/8.9.0", private=True)
            self.requires("glm/0.9.9.3@kingfisher-client-lib/stable", private=True)

    def build(self):
        definitions = dict()
        definitions["ENABLE_TESTING"] = self.options.enable_testing
        definitions["ENABLE_FUNCTIONAL_TESTS"] = self.options.enable_functional_tests
        definitions["PROJECT_VERSION"] = str(self.version)
        definitions["CMAKE_BUILD_TYPE"] = self.settings.build_type

        cmake = CMake(self)

        cmake.configure(definitions, build_script_folder=".")
        cmake.build()

    def package(self):
        pass

    def package_info(self):
        pass
