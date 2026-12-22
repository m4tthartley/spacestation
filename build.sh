##
##	Created by Matt Hartley on 10/12/2025.
##	Copyright 2025 GiantJelly. All rights reserved.
##

# make
# mv ./n64jam2025.z64 ./build/


running=$(pgrep game)

set -e
mkdir ./build -p

optim=-O0

echo "Building asset compiler..."
gcc _asset_compiler.c -g $(coreconfig) -o ./build/assets

echo "Compiling assets..."
./build/assets

if [ -z $running ]; then
	echo "Building executable..."
	gcc sys_pc.c -g $(coreconfig) -lX11 -lGL -lXi -lXfixes -o ./build/game $optim
else
	echo "Game is currently running"
fi

echo "Building game library..."
gcc sys_pc.c -g $(coreconfig) -lX11 -lGL -o ./build/game.tmp.so -shared -fPIC $optim
mv ./build/game.tmp.so ./build/game.so

# ./build/game

# TODO: When compiled with CLANG, the rasterizer is completely borked
