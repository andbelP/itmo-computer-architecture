#include <string>
#include <iostream>
#include <filesystem>
#include <fstream>


int main(int argc, char** argv){
    if(argc != 3){
        std::cerr << "Invalid count of args";
        return 1;
    }

    std::filesystem::path elf_file_path(argv[1]);
    std::filesystem::path output_file_path(argv[2]);

    std::fstream input_file(elf_file_path, std::ios::in);
    std::fstream output_file(output_file_path, std::ios::out);

    std::cout << std::filesystem::current_path();

    char read_file[10]{};
    input_file.read(read_file,9);
    output_file.write(read_file,9);
    std::cout << 1;
}