bigfiletest create t_small.dat 500 101
bigfiletest check t_small.dat 500 101
rm t_small.dat

bigfiletest create t_5k.dat 5120 102
bigfiletest check t_5k.dat 5120 102
rm t_5k.dat

bigfiletest create t_512k.dat 512017 103
bigfiletest check t_512k.dat 512017 103
rm t_512k.dat

bigfiletest create t_short.dat 1024 104
bigfiletest check t_short.dat 5000 104
rm t_short.dat

bigfiletest create t_300k.dat 307200 105
bigfiletest check t_300k.dat 307200 105
bigfiletest corrupt t_300k.dat 200000
bigfiletest check t_300k.dat 307200 105
bigfiletest corrupt t_300k.dat 200000
bigfiletest check t_300k.dat 307200 105
rm t_300k.dat

bigfiletest create t_nearmax.dat 66560000 106
bigfiletest check t_nearmax.dat 66560000 106
rm t_nearmax.dat

bigfiletest create t_exactmax.dat 67382272 107
bigfiletest check t_exactmax.dat 67382272 107
rm t_exactmax.dat
