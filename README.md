# 🗂️ File System Simulator in C

A lightweight **in-memory file system simulator** fully implemented in **pure C**.  
This project demonstrates how file systems work internally using **structs, pointers, dynamic memory allocation, linked lists, and binary file I/O**.

Perfect for learning low-level concepts used in:
- Embedded systems
- Operating systems
- File system design
- Memory management in C

---

## 🚀 Features

### 📁 File Operations
- `create <name>` → Create a new file  
- `write <name> <text>` → Write content (overwrite)  
- `append <name> <text>` → Append text to existing content  
- `read <name>` → Display a file's content  
- `delete <name>` → Remove a file  
- `list` → Show all files and their sizes  

---

## 💾 Saving & Loading (Persistence)

The simulator supports exporting and importing all files:

- `save <path>`  
  Saves all files into a single **binary file** (e.g. `myfs.bin`)

- `load <path>`  
  Loads files back into memory from the binary file

This mimics how real file systems store metadata and binary data.

---

## 🧠 Internal Architecture

The project uses:

### ✔ **Linked List**  
Each file is represented as a node:

```c
typedef struct File {
    char name[64];
    unsigned char *data;
    size_t size;
    struct File *next;
} File;




✔ Dynamic Memory
------------------------------

malloc for file creation

realloc when appending

free when deleting or rewriting





✔ Binary Serialization
-------------------------------
The save function stores:

number of files

file names

file sizes

raw binary data





🖥️ How to Compile
-----------------------------
Using GCC:
gcc fs_simulator.c -o fs
./fs

On Windows (PowerShell):
gcc fs_simulator.c -o fs.exe
.\fs.exe



🧪 Example Session
------------------------------------------
create note
write note hello world
append note !!!
read note
list
save myfs.bin
exit

Reloading later:
------------------
load myfs.bin
list
read note






📌 Why This Project Is Valuable
------------------------------------
This project demonstrates strong knowledge of:

Memory management

Pointer manipulation

Manual data structures

File I/O

System-level thinking

Which are essential skills for:

🔧 Embedded Firmware Engineer
-------------------------------
🖥️ C/C++ Developer
⚙️ System Programmer
🧩 OS / Kernel basics




