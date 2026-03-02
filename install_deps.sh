#!/bin/bash

SRC_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" &>/dev/null && pwd)
PKG_DOWNLOAD_DIR=${SRC_DIR}/.pkgs
THIRD_PARTY_DIR=${SRC_DIR}/third_party

rm -rf ${PKG_DOWNLOAD_DIR}
mkdir ${PKG_DOWNLOAD_DIR}

echo ${PKG_DOWNLOAD_DIR}

# Download and install libuv-v1.50.0.tar.gz (vendored)
pkg_libuv="libuv-v1.50.0"
wget -P ${PKG_DOWNLOAD_DIR}  https://dist.libuv.org/dist/v1.50.0/libuv-v1.50.0.tar.gz 
tar -xvf ${PKG_DOWNLOAD_DIR}/${pkg_libuv}.tar.gz -C ${THIRD_PARTY_DIR}
mv -f ${THIRD_PARTY_DIR}/${pkg_libuv} ${THIRD_PARTY_DIR}/libuv

# Download and install boost-1.84.0.tar.gz
pkg_boost="boost-1.84.0"
wget -P ${PKG_DOWNLOAD_DIR} https://archives.boost.io/release/1.84.0/source/boost_1_84_0.tar.gz
tar -xvf ${PKG_DOWNLOAD_DIR}/${pkg_boost}.tar.gz -C ${THIRD_PARTY_DIR}
mv -f ${THIRD_PARTY_DIR}/boost_1_84_0 ${THIRD_PARTY_DIR}/boost
mkdir ${THIRD_PARTY_DIR}/boost/dist
${THIRD_PARTY_DIR}/boost/bootstrap.sh --prefix=${THIRD_PARTY_DIR}/boost/dist
${THIRD_PARTY_DIR}/boost/b2 install cxxflags="-std=c++17"

# Download and install fmt 11.1.4
pkg_fmt="fmt-11.1.4"
wget -P ${PKG_DOWNLOAD_DIR} https://github.com/fmtlib/fmt/archive/refs/tags/11.1.4.tar.gz
tar -xvf ${PKG_DOWNLOAD_DIR}/11.1.4.tar.gz -C ${THIRD_PARTY_DIR}
mv -f ${THIRD_PARTY_DIR}/fmt-11.1.4 ${THIRD_PARTY_DIR}/fmt
mkdir ${THIRD_PARTY_DIR}/fmt/dist
cd ${THIRD_PARTY_DIR}/fmt/dist
cmake -DCMAKE_INSTALL_PREFIX=${THIRD_PARTY_DIR}/fmt/dist -DBUILD_SHARED_LIBS=TRUE -DCMAKE_POSITION_INDEPENDENT_CODE=TRUE ..
make -j && make install

# Download and install msgpack-c 7.0.0
pkg_msgpack="msgpack-c"
git clone -b cpp-7.0.0 https://github.com/msgpack/msgpack-c.git ${THIRD_PARTY_DIR}/msgpack

# Download and install pybind11 2.13
pkg_msgpack="pybind11"
git clone -b v2.13 https://github.com/pybind/pybind11.git ${THIRD_PARTY_DIR}/pybind11

# Download and install arrow 16.1.0
pkg_msgpack="arrow"
git clone -b release-16.1.0-rc1 https://github.com/apache/arrow.git ${THIRD_PARTY_DIR}/arrow
cd ${THIRD_PARTY_DIR}/arrow
git submodule update --init
mkdir dist
cd cpp
cmake -DCMAKE_INSTALL_PREFIX=${THIRD_PARTY_DIR}/arrow/dist -DARROW_CSV=ON -DARROW_JSON=ON -DARROW_FILESYSTEM=ON -DARROW_COMPUTE=ON -DARROW_DATASET=ON -DARROW_PARQUET=ON -DPARQUET_REQUIRE_ENCRYPTION=ON -DARROW_BUILD_SHARED=ON .
make -j && make install

# pyarrow, same version with arrow-cpp
cd /home/third_party/arrow/python
PYARROW_WITH_COMPUTE=1 PYARROW_PARALLEL=32 PYARROW_WITH_CSV=1 PYARROW_WITH_JSON=1 PYARROW_WITH_FILESYSTEM=1 PYARROW_WITH_DATASET=1 PYARROW_WITH_PARQUET=1 python setup.py build_ext --bundle-arrow-cpp bdist_wheel
pip install dist/pyarrow-16.1.0-cp38-cp38-linux_x86_64.whl

# Download and install nanoarrow v0.7.0 (vendored)
wget -P ${PKG_DOWNLOAD_DIR} https://github.com/apache/arrow-nanoarrow/releases/download/apache-arrow-nanoarrow-0.7.0/apache-arrow-nanoarrow-0.7.0.tar.gz
tar -xvf ${PKG_DOWNLOAD_DIR}/apache-arrow-nanoarrow-0.7.0.tar.gz -C ${PKG_DOWNLOAD_DIR}
python ${PKG_DOWNLOAD_DIR}/apache-arrow-nanoarrow-0.7.0/ci/scripts/bundle.py   --source-output-dir=${THIRD_PARTY_DIR}/nanoarrow  \
 --include-output-dir=${THIRD_PARTY_DIR}/nanoarrow/include/nanoarrow   --header-namespace=   --with-device   --with-ipc   --with-testing   --with-flatcc

rm -rf ${PKG_DOWNLOAD_DIR}


# Install ray
python3 -m pip install ray
