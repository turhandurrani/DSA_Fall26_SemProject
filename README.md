# DSA_Fall26_SemProject
Repository for CS222 Project by Turhan (2025854) and Shiza Tashfin (2025789)

How to build:

The project contains two programs:
- **Admin**: Console Based Management
- **Display**: SFML Window that shows standings, results, fixtures, bracket, and top scorers

### Windows (Ensure MSYS2 is installed and C++17 or above is installed)
1. Open MSYS2 UCRT64 Terminal 
2. Install compiler, make, and SFML:
    ``` bash
   pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-make mingw-w64-ucrt-x86_64-sfml
    ```
4. Build both programs:
    ``` bash
    cd "/c/path/to/project"
    mkdir -p build
    g++ -std=c++17 -Wall -Icommon admin/*.cpp common/*.cpp -o build/admin.exe
    g++ -std=c++17 -Wall -Icommon display/*.cpp common/*.cpp -o build/display.exe -lsfml-graphics -lsfml-window -lsfml-system
    ```

### macOS
1. Install the compiler tools and SFML:
   ```bash
   xcode-select --install
   brew install sfml
   ```
2. Build both programs:
   ```bash
   cd path/to/project
   make
   ```

### Before Running:
- Put a font.ttf file in the project folder 

### Things to Note:
Run both programs **from the project folder**, because they read `tournament.dat` and `font.ttf` from there. Use two separate terminals:

| ------- |       macOS       |         Windows       |
| Admin   | `./build/admin`   | `./build/admin.exe`   |
| Display | `./build/display` | `./build/display.exe` |

- The display will automatically update within 2 seconds of changes made in the admin terminal
- Sometimes a save will not occur. This may be due to the tournament.dat file being in use by the display, and no change will be noticed on the display. Simply retry after a moment.