#include <iostream>
#include <filesystem>
#include <fstream>
#include <unordered_map>
#include <vector>
#include <string>
#include <iomanip>
#include <sstream>
#include <openssl/evp.h>

namespace fs = std::filesystem;


std::string calculate_sha1(const fs::path& filepath) {
    std::ifstream file(filepath, std::ios::binary);
    if (!file.is_open()) {
        throw std::runtime_error("Не удалось открыть файл: " + filepath.string());
    }

    EVP_MD_CTX* mdctx = EVP_MD_CTX_new();
    if (!mdctx) {
        throw std::runtime_error("Ошибка инициализации контекста OpenSSL");
    }

    if (EVP_DigestInit_ex(mdctx, EVP_sha1(), nullptr) != 1) {
        EVP_MD_CTX_free(mdctx);
        throw std::runtime_error("Ошибка инициализации SHA-1");
    }

  
    char buffer[8192];
    while (file.read(buffer, sizeof(buffer)) || file.gcount() > 0) {
        if (EVP_DigestUpdate(mdctx, buffer, file.gcount()) != 1) {
            EVP_MD_CTX_free(mdctx);
            throw std::runtime_error("Ошибка обновления хэша");
        }
    }

    unsigned char hash[EVP_MAX_MD_SIZE];
    unsigned int hash_len = 0;
    if (EVP_DigestFinal_ex(mdctx, hash, &hash_len) != 1) {
        EVP_MD_CTX_free(mdctx);
        throw std::runtime_error("Ошибка финализации хэша");
    }
    EVP_MD_CTX_free(mdctx);

   
    std::ostringstream oss;
    for (unsigned int i = 0; i < hash_len; ++i) {
        oss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(hash[i]);
    }
    return oss.str();
}


void replace_with_hard_link(const fs::path& original, const fs::path& duplicate) {
  
    std::error_code ec;
    if (fs::equivalent(original, duplicate, ec)) {
        std::cout << "[Пропуск] Уже жёсткая ссылка: " << duplicate << "\n";
        return;
    }

   
    fs::path temp_link = duplicate;
    temp_link += ".tmp_dedup_link";

    fs::remove(temp_link, ec); 
    fs::create_hard_link(original, temp_link, ec);
    if (ec) {
        std::cerr << "[Ошибка] Не удалось создать жёсткую ссылку для " << duplicate 
                  << ": " << ec.message() << "\n";
        return;
    }

    
    fs::rename(temp_link, duplicate, ec);
    if (ec) {
        fs::remove(temp_link);
        std::cerr << "[Ошибка] Не удалось заменить файл " << duplicate 
                  << ": " << ec.message() << "\n";
        return;
    }

    std::cout << "[Заменено] " << duplicate << " -> " << original << "\n";
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Использование: " << argv[0] << " <путь_к_каталогу>\n";
        return 1;
    }

    fs::path target_dir(argv[1]);
    if (!fs::exists(target_dir) || !fs::is_directory(target_dir)) {
        std::cerr << "Ошибка: Указанный путь не существует или не является каталогом.\n";
        return 2;
    }

   
    std::unordered_map<std::string, fs::path> hash_map;
    size_t total_files = 0;
    size_t replaced_files = 0;

    std::cout << "Сканирование каталога: " << fs::canonical(target_dir) << "\n\n";

    
    for (const auto& entry : fs::recursive_directory_iterator(
             target_dir, fs::directory_options::skip_permission_denied)) {
        
       
        if (!entry.is_regular_file() || entry.is_symlink()) {
            continue;
        }

        total_files++;
        const fs::path& current_path = entry.path();

        try {
            std::string file_hash = calculate_sha1(current_path);

            auto it = hash_map.find(file_hash);
            if (it == hash_map.end()) {
                
                hash_map[file_hash] = current_path;
            } else {
               
                const fs::path& original_path = it->second;
                if (!fs::equivalent(original_path, current_path)) {
                    replace_with_hard_link(original_path, current_path);
                    replaced_files++;
                }
            }
        } catch (const std::exception& e) {
            std::cerr << "[Ошибка чтения] " << e.what() << "\n";
        }
    }

    std::cout << "\nГотово! Проверено файлов: " << total_files 
              << ", заменено на жёсткие ссылки: " << replaced_files << "\n";

    return 0;
}
