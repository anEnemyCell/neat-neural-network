import os

def collect_cpp_h_files(root_dir):
    cpp_h_files = []
    for dirpath, _, filenames in os.walk(root_dir):
        for filename in filenames:
            if filename.endswith(('.cpp', '.h')):
                full_path = os.path.join(dirpath, filename)
                rel_path = os.path.relpath(full_path, root_dir).replace("\\", "/")
                cpp_h_files.append((rel_path, full_path))
    return sorted(cpp_h_files)

def write_combined_file(file_list, output_path):
    with open(output_path, 'w', encoding='utf-8') as out_file:
        for rel_path, full_path in file_list:
            out_file.write(f"// {rel_path}\n")
            with open(full_path, 'r', encoding='utf-8', errors='ignore') as f:
                out_file.write(f.read())
            out_file.write("\n\n")

if __name__ == "__main__":
    root_directory = os.getcwd()
    output_filename = "combined_sources.txt"
    files = collect_cpp_h_files(root_directory)
    write_combined_file(files, os.path.join(root_directory, output_filename))
    print(f"Combined file written to {output_filename}")