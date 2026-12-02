# CC105 Terminal Assessment 3 — Group 04

**Project:** Smart City Infrastructure and Resource Management System  
**Scenario:** Waste Collection Equipment  
**Section:** BSIT 2.4

**Members:** 
Cadauan, Anthony C

Maguigad, William A.

Madriaga, Jared Jake R.

Artista, Ashanti P.

Protacio Santino Adelrey R

## Requirements
- C++17 compiler (GCC or compatible)
- Terminal or command prompt

## Clean build
Run from the project root:

```bash
g++ -std=c++17 -Wall -Wextra -pedantic -Werror -O2 src/main.cpp -o smart_city
```

Windows PowerShell output name:

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic -Werror -O2 src/main.cpp -o smart_city.exe
```

## Run

Linux/macOS:

```bash
./smart_city
```

Windows PowerShell:

```powershell
.\smart_city.exe
```

## Demonstration data
The program initializes the demonstration records in `src/main.cpp`. Matching CSV copies are in `data/`:
- `assets.csv`: 10 assets
- `requests.csv`: 6 requests
- `locations.csv`: 7 locations
- `road_links.csv`: 6 two-way links

## Required demonstrations
- BST and hash table return the same asset record.
- Separate-chaining collision: IDs 104 and 114 both map to bucket 4 (table size 10).
- Heap order: urgency descending, then arrival order ascending.
- Group 04 route: A → D → E → F (3 links).
- G (Closed Disposal Bay) is isolated; an unreachable request remains pending.
- Asset report sorts by name, then ID.

## Isolated test runs
These options load the same assets and locations but use a focused request queue for the corresponding acceptance test:

```bash
./smart_city --test-route
./smart_city --test-unreachable
./smart_city --test-empty
```

- `--test-route`: one urgency-5 request for asset 650 at F, to verify the assigned A-to-F BFS route.
- `--test-unreachable`: one urgency-5 request for asset 872 at isolated location G, to verify that route preview and dispatch leave it pending.
- `--test-empty`: empty request heap, to verify empty-queue handling.

## Memory check
With GCC AddressSanitizer:

```bash
g++ -std=c++17 -Wall -Wextra -pedantic -fsanitize=address -fno-omit-frame-pointer -g src/main.cpp -o smart_city_asan
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 ./smart_city_asan
```

## Test evidence
Console evidence for T1-T9 is stored in `tests/evidence/`. The technical manual and worksheet are provided separately as PDFs.
