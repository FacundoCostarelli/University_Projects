# C Multiple-Purpose Function Libraries

## Overview

This repository contains a collection of **reusable C utility libraries**, **exam solutions**, **book exercises**, and **reference materials** developed during the **Informática 1** course at the **Universidad Tecnológica Nacional — Buenos Aires (UTNBA)** in **2022**.

It serves as a professional portfolio of C programming skills covering data structures, file I/O, networking, sorting algorithms, string manipulation, and more.

> 📖 For the Spanish version of this document, see [README_ESP.md](README_ESP.md).

---

## Repository Structure

| Folder | Description |
|---|---|
| **Libraries/** | Reusable C utility functions organized by topic (Strings, Sorting, LinkedLists, Matrix, FileIO, Math, Bitwise, Encryption, Conversion, Signals, Networking, Misc) |
| **Exams/** | Exam solutions from Informática 1 at UTNBA — midterms, finals, recovery exams, and practice problems |
| **Book_Exercises/** | Solved exercises from *"How to Program in C"* by Deitel & Deitel |
| **Reference_Docs/** | Reference PDFs and documentation in English and Spanish |
| **Theory_Notes/** | Theory notes and study materials for exam preparation, and a report on [bit fields in C](Theory_Notes/Bit_Fields_In_C) in English and Spanish |

---

## Libraries Overview

| Module | Description |
|---|---|
| `Strings/` | Custom string manipulation functions (copy, compare, tokenize, etc.) |
| `Sorting/` | Sorting algorithms (bubble sort, selection sort, insertion sort, etc.) |
| `LinkedLists/` | Singly/doubly linked lists, queues, stacks, and recursive algorithms |
| `Matrix/` | Matrix operations (creation, addition, subtraction, multiplication) and interactive menu |
| `FileIO/` | File handling utilities: binary read/write, copy, rename, filtering |
| `Math/` | Mathematical functions |
| `Bitwise/` | Bitwise operation utilities |
| `Encryption/` | String encryption/decryption functions |
| `Conversion/` | Integer-to-string and string-to-long conversions |
| `Signals/` | UNIX signal handling examples |
| `Networking/` | Socket library and server-client implementation |
| `Misc/` | Miscellaneous utilities (random numbers, array reversal, etc.) |

---

## Code Samples
Every function is commented in Spanish and English. Some samples:

![Linked list insertion](Code%20Snippet%20Screenshots/Screenshot_LinkedLists.png)
*`LinkedLists/`: inserting a node at the head of a list.*

![Bitwise operations](Code%20Snippet%20Screenshots/Screenshot_Bitwise.png)
*`Bitwise/`: setting and clearing a bit with masks.*

![Socket connection](Code%20Snippet%20Screenshots/Screenshot_Networking.png)
*`Networking/`: connecting a client to a TCP server.*

More screenshots are in the [Code Snippet Screenshots](Code%20Snippet%20Screenshots) folder.

---

## Installation and Usage
```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/C_Multiple_Purpose_Functions_Libraries/Libraries"
```

Each module has its sources (`.c`) and header (`.h`), and most include an example `main.c`. To try one, for instance the bitwise module:

```bash
cd Bitwise
gcc main.c bit_ops.c -o example
./example
```

```text
=== PrintBits ===
b:10100101
En hexadecimal / In hexadecimal: (0xA5)
```
*Excerpt of the output.*

To use it in another program, copy the `.c` and `.h` files, include the header and compile both files together. Each module is documented in [Libraries](Libraries/README_ENG.md).

---

## Course Information

- **Subject**: Informática 1
- **University**: Universidad Tecnológica Nacional — Buenos Aires (UTNBA)
- **Year**: 2022
- **Language**: C (C99/C11)
- **Platform**: Linux (GCC), with some exercises also built in Qt Creator

---

## Author

**Facundo Costarelli** — Electronics Engineering Student, UTNBA

With the collaboration of Francisco Javier Germaniez.

---

## License

This project is licensed under the GNU General Public License v3.0. See the [LICENSE](../LICENSE) file.
