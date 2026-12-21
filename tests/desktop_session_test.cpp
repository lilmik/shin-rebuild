#include "../platforms/desktop/session.hpp"
#include <cassert>

int main(int argc, char** argv) {
    if (argc != 2) return 1;
    using shin::desktop::parse_number;
    assert(parse_number("1", 1, 7) == 1);
    assert(parse_number("7", 1, 7) == 7);
    for (auto text : {"", "0", "8", "1abc", "-2147483648", "2147483648"}) {
        try {
            parse_number(text, 1, 7);
            return 2;
        } catch (const std::invalid_argument&) {}
    }

    auto path = std::filesystem::path(argv[1]) / "progress.dat";
    shin::ProgressSave original;
    original.stages = 7;
    original.bonus.fill(true);
    original.save(path);
    original.save(path);
    shin::desktop::SessionProgress fresh(path, true);
    assert(fresh.stages == 1 && fresh.complete(0) && fresh.unlock(0));
    std::string error;
    assert(fresh.persist(error) && error.empty());
    for (auto suffix : {"", ".bak"}) {
        shin::ProgressSave check;
        assert(check.read(path.string() + suffix));
        assert(check.stages == 7 && check.bonus == original.bonus);
    }
    assert(!std::filesystem::exists(path.string() + ".tmp"));
    shin::desktop::SessionProgress normal(path, false);
    assert(normal.stages == 7);
    normal.bonus[0] = false;
    assert(normal.persist(error));
    assert(!shin::desktop::SessionProgress(path, false).bonus[0]);
}
