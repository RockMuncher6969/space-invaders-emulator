# Intel8080/Space Invaders Emulator
This is my implementation of an Intel8080 emulator that runs Space Invaders, written purely in C.

<img width="552" height="632" alt="image" src="https://github.com/user-attachments/assets/3db4a3c5-e9bf-47ec-b421-099dd1e345a0" />

## How to compile
Currently I have only tested compilation with Debian Linux and Windows 11, other operating systems may not work
1. Clone this repository
2. mkdir build
3. cd build
4. cmake .. -G "Ninja"
5. ninja

## How to run
Make sure you have a folder named "invaders" in the same directory as the executable
with the original invaders.e, invaders.f, invaders.g, invaders.h files

Once compiled simply double click the executable or in terminal 
navigate to the directory with the executable and type:

./space-invaders

If you are on windows make sure SDL3.dll and SDL3_mixer.dll are in the executable's directory

## How to play
C - Insert coin<br>
A - Move left<br>
D - Move right<br>
SPACE - Shoot<br>
1 - 1 Player<br>
2 - 2 Player<br>
