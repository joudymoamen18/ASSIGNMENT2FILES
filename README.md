# Modified B-Tree Index (Assignment 2)

C++ implementation of a binary-file Modified B-Tree index (`M = 5` keys per node, `11` integers per node).

## Project Structure

- `IndexFile.h` / `IndexFile.cpp` — Binary file creation, display, node read/write, and free-node list management (Person 1)
- `Search.cpp` — `SearchARecord` tree traversal and cycle protection (Person 2)
- `Insert.h` / `Insert.cpp` — `InsertNewRecordAtIndex`, leaf path tracking, non-full insertion, and separator raising (Person 3)
- `Overflow.cpp` — `handleLeafOverflow`: leaf redistribution on insert (Person 5) and leaf/internal/root splitting (Person 4)
- `main.cpp` — Interactive CLI & automated PDF Pages 1–9 demo driver
- `tests/` — Module and integration test suites (`test_person1.cpp` through `test_person5.cpp`)

## Build & Run

### Main Program (Interactive Demo)
```powershell
g++ -std=c++17 -Wall -Wextra *.cpp -o btree.exe; .\btree.exe
```

### Run Tests (PowerShell)
```powershell
# Person 1: File & free-list management
g++ -std=c++17 -Wall -Wextra IndexFile.cpp tests\test_person1.cpp -o test1.exe; .\test1.exe

# Person 2: Search
g++ -std=c++17 -Wall -Wextra IndexFile.cpp Search.cpp tests\test_person2.cpp -o test2.exe; .\test2.exe

# Person 3: Basic insertion
g++ -std=c++17 -Wall -Wextra IndexFile.cpp Search.cpp Insert.cpp Overflow.cpp tests\test_person3.cpp -o test3.exe; .\test3.exe

# Person 4: Node splitting
g++ -std=c++17 -Wall -Wextra IndexFile.cpp Search.cpp Insert.cpp Overflow.cpp tests\test_person4.cpp -o test4.exe; .\test4.exe

# Person 5: Redistribution & full PDF Pages 1-9 integration
g++ -std=c++17 -Wall -Wextra IndexFile.cpp Search.cpp Insert.cpp Overflow.cpp tests\test_person5.cpp -o test5.exe; .\test5.exe
```
