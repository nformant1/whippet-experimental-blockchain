package=liboqs

# Cross-compile support: tell CMake about the depends host toolchain.
$(package)_cmake_opts=-DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_LIBDIR=lib -DOQS_DIST_BUILD=ON -DOQS_BUILD_ONLY_LIB=ON -DOQS_USE_OPENSSL=OFF -DBUILD_SHARED_LIBS=OFF
$(package)_cmake_opts+=-DCMAKE_C_COMPILER="$(host_CC)" -DCMAKE_AR=$(host_AR) -DCMAKE_RANLIB=$(host_RANLIB)
$(package)_cmake_opts_mingw32=-DCMAKE_SYSTEM_NAME=Windows -DCMAKE_SYSTEM_PROCESSOR=$(host_arch) -DCMAKE_RC_COMPILER=$(host_toolchain)windres
$(package)_cmake_opts_darwin=-DCMAKE_SYSTEM_NAME=Darwin

ifneq ($(LIBOQS_RACCOON),)
# Raccoon fork (edtubbs/liboqs) — Falcon-512, Dilithium2, and Raccoon-G-44
$(package)_version=v0.0.3
$(package)_download_path=https://github.com/edtubbs/liboqs/archive/refs/tags
$(package)_file_name=$($(package)_version).tar.gz
$(package)_sha256_hash=fcacef5451fd63610b53f4483f7ef79eaa28173ffb1fcce353400ec992d4c846

define $(package)_build_cmds
	mkdir -p build && cd build && \
	cmake $($(package)_cmake_opts) $($(package)_cmake_opts_$(host_os)) \
		-DOQS_ENABLE_SIG_RACCOON_G=ON -DOQS_ENABLE_SIG_raccoon_g_44=ON \
		-DOQS_MINIMAL_BUILD="KEM_ml_kem_768;SIG_falcon_512;SIG_falcon_1024;SIG_ml_dsa_44;SIG_ml_dsa_65;SIG_ml_dsa_87;SIG_slh_dsa_pure_shake_128s;SIG_slh_dsa_pure_shake_128f;SIG_raccoon_g_44" \
		-DCMAKE_INSTALL_PREFIX=$(host_prefix) .. && \
	$(MAKE)
endef

else
# Upstream liboqs (open-quantum-safe) — Falcon-512 and Dilithium2 only
$(package)_version=0.15.0
$(package)_download_path=https://github.com/open-quantum-safe/liboqs/archive/refs/tags
$(package)_file_name=$($(package)_version).tar.gz
$(package)_sha256_hash=3983f7cd1247f37fb76a040e6fd684894d44a84cecdcfbdb90559b3216684b5c

define $(package)_build_cmds
	mkdir -p build && cd build && \
	cmake $($(package)_cmake_opts) $($(package)_cmake_opts_$(host_os)) \
		-DOQS_MINIMAL_BUILD="KEM_ml_kem_768;SIG_falcon_512;SIG_falcon_1024;SIG_ml_dsa_44;SIG_ml_dsa_65;SIG_ml_dsa_87;SIG_slh_dsa_pure_shake_128s;SIG_slh_dsa_pure_shake_128f" \
		-DCMAKE_INSTALL_PREFIX=$(host_prefix) .. && \
	$(MAKE)
endef

endif

define $(package)_stage_cmds
	cd build && $(MAKE) DESTDIR=$($(package)_staging_dir) install
endef
