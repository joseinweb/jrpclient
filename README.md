To build 
cmake  -B build   -DBUILD_UNIT_TESTS=ON  -DCMAKE_INSTALL_INCLUDEDIR=.   -DCMAKE_PREFIX_PATH="/home/jose/Work/install"  -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_FLAGS=" -g -std=c++14 -I ~/Work/eshelpers/packager -I /home/jose/Work/install/include -L/home/jose/Work/install/lib

nake -C build