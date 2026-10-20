#include "test_framework.hpp"
#include "vector_cache.hpp"
#include <filesystem>

namespace fs = std::filesystem;

// saved ids and vectors are loaded back unchanged
TEST(vector_cache_round_trip) {
    fs::path dir = fs::temp_directory_path() / "emiris_test_cache";
    fs::remove_all(dir);
    std::string file = (dir / "sub" / "set.bin").string();

    VectorSet set;
    set.ids = {"v_bird/2", "im1.jpg"};
    set.vectors = {{0.5f, 0.25f, 0.25f}, {0.0f, 1.0f, 0.0f}};
    saveVectorSet(file, set);

    VectorSet loaded;
    CHECK(loadVectorSet(file, loaded));
    CHECK(loaded.ids == set.ids);
    CHECK(loaded.vectors == set.vectors);

    // a missing file is not an error, a cut file is
    CHECK(!loadVectorSet((dir / "missing.bin").string(), loaded));
    fs::resize_file(file, fs::file_size(file) - 3);
    CHECK_THROWS(loadVectorSet(file, loaded), std::runtime_error);

    fs::remove_all(dir);
}
