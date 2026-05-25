
if [[ ! -d build ]]
then
    ./build.sh
fi

if [ -f build/$1/$1 ]
then
    ./build/$1/$1
fi

