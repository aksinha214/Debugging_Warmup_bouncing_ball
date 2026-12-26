// Intentionally unsafe demonstrations. Build/run one mode at a time, native only.
#include <iostream>
#include <string>

int main(int argc, char *argv[])
{
    if (argc != 2) {
        std::cout << "Choose one mode: null | out-of-bounds | double-delete | use-after-free\n";
        return 0;
    }
    const std::string mode = argv[1];
    if (mode == "null") {
        int *value = nullptr;
        std::cout << *value << '\n';
    } else if (mode == "out-of-bounds") {
        int *values = new int[3]{10, 20, 30};
        volatile int result = values[8];
        std::cout << result << '\n';
        delete[] values;
    } else if (mode == "double-delete") {
        int *value = new int(42);
        delete value;
        delete value;
    } else if (mode == "use-after-free") {
        int *value = new int(42);
        delete value;
        volatile int result = *value;
        std::cout << result << '\n';
    } else {
        std::cout << "Unknown mode.\n";
        return 1;
    }
    return 0;
}
