#include<bits/stdc++.h>
#include<filesystem>
// For SHA-256 Hashing.
// Using a simple, header-only implementation to avoid heavy dependencies like OpenSSL.
// Source: https://github.com/okdshin/picosha2
#include "picosha2.h"
using namespace std;

// --- CONFIGURATION ---
const size_t CHUNK_SIZE = 16; 
const string ARCHIVE_DIR = ".archive";
const string CHUNKS_DIR = ARCHIVE_DIR + "/chunks";
const string MANIFESTS_DIR = ARCHIVE_DIR + "/manifests";

// --- HELPER FUNCTIONS ---

/**
 * @brief Creates necessary directories for the archive if they don't exist.
 */
void setup_directories() {
    filesystem::create_directory(ARCHIVE_DIR);
    filesystem::create_directory(CHUNKS_DIR);
    filesystem::create_directory(MANIFESTS_DIR);
}

/**
 * @brief Calculates the SHA-256 hash of a vector of characters.
 * @param data The input data chunk.
 * @return A 64-character hexadecimal string representing the hash.
 */
string calculate_sha256(const vector<char>& data) {
    return picosha2::hash256_hex_string(data.begin(), data.end());
}

// --- CORE LOGIC ---

/**
 * @brief Archives a single file.
 * @param file_path The path to the file to be archived.
 */
void archive_file(const filesystem::path& file_path) {
    cout << "Archiving file: " << file_path << endl;

    // 1. Open the input file for reading in binary mode.
    ifstream input_file(file_path, ios::binary);
    if (!input_file.is_open()) {
        cerr << "Error: Could not open file " << file_path << endl;
        return;
    }

    vector<string> manifest_hashes;
    vector<char> buffer(CHUNK_SIZE);
    size_t total_chunks = 0;
    size_t new_chunks = 0;

    // 2. Read the file chunk by chunk.
    while (!input_file.eof()) {
        input_file.read(buffer.data(), CHUNK_SIZE);
        streamsize bytes_read = input_file.gcount();

        if (bytes_read == 0) {
            continue;
        }

        // Resize buffer to actual bytes read for hashing
        buffer.resize(bytes_read);
        total_chunks++;

        // 3. For each chunk, calculate its hash.
        string hash = calculate_sha256(buffer);
        manifest_hashes.push_back(hash);

        // 4. Check if the chunk already exists in our storage.
        filesystem::path chunk_path = filesystem::path(CHUNKS_DIR) / hash;
        if (!filesystem::exists(chunk_path)) {
            // 5. If not, save the chunk data. The filename is the hash.
            ofstream chunk_file(chunk_path, ios::binary);
            chunk_file.write(buffer.data(), bytes_read);
            new_chunks++;
        }
    }

    // 6. Create and save the manifest file.
    string manifest_name = file_path.filename().string();
    filesystem::path manifest_path = filesystem::path(MANIFESTS_DIR) / manifest_name;
    ofstream manifest_file(manifest_path);

    for (const auto& hash : manifest_hashes) {
        manifest_file << hash << endl;
    }

    cout << "Archive complete." << endl;
    cout << " - Total chunks processed: " << total_chunks << endl;
    cout << " - New chunks added to store: " << new_chunks << " (Deduplicated " << total_chunks - new_chunks << " chunks)" << endl;
    cout << " - Manifest created at: " << manifest_path << endl;
}

/**
 * @brief Extracts a file using its manifest.
 * @param manifest_name The name of the manifest (usually the original filename).
 * @param output_path The path where the restored file will be saved.
 */
void extract_file(const string& manifest_name, const filesystem::path& output_path) {
    cout << "Extracting from manifest: " << manifest_name << " to " << output_path << endl;

    // 1. Find and open the manifest file.
    filesystem::path manifest_path = filesystem::path(MANIFESTS_DIR) / manifest_name;
    if (!filesystem::exists(manifest_path)) {
        cerr << "Error: Manifest file not found: " << manifest_path << endl;
        return;
    }
    ifstream manifest_file(manifest_path);

    // 2. Open the output file for writing in binary mode.
    ofstream output_file(output_path, ios::binary);
    if (!output_file.is_open()) {
        cerr << "Error: Could not create output file " << output_path << endl;
        return;
    }

    string hash;
    // 3. Read each hash from the manifest.
    while (getline(manifest_file, hash)) {
        filesystem::path chunk_path = filesystem::path(CHUNKS_DIR) / hash;

        if (!filesystem::exists(chunk_path)) {
            cerr << "Error: Missing chunk " << hash << "! Archive is corrupt." << endl;
            // Clean up by removing the potentially partial output file
            output_file.close();
            filesystem::remove(output_path);
            return;
        }

        // 4. Read the corresponding chunk data.
        ifstream chunk_file(chunk_path, ios::binary);
        vector<char> buffer(CHUNK_SIZE);
        chunk_file.read(buffer.data(), CHUNK_SIZE);
        
        // 5. Write the chunk data to the output file.
        output_file.write(buffer.data(), chunk_file.gcount());
    }

    cout << "Extraction complete." << endl;
}

void print_usage() {
    cout << "Usage:" << endl;
    cout << "  ./archiver archive <file_to_archive>" << endl;
    cout << "  ./archiver extract <manifest_name> <output_path>" << endl;
}

// --- MAIN FUNCTION ---
int main(int argc, char* argv[]) {
    if (argc < 3) {
        print_usage();
        return 1;
    }

    setup_directories();

    string command = argv[1];

    if (command == "archive" && argc == 3) {
        archive_file(argv[2]);
    } else if (command == "extract" && argc == 4) {
        extract_file(argv[2], argv[3]);
    } else {
        print_usage();
        return 1;
    }

    return 0;
}
