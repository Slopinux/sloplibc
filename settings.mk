# What sdk/component.mk has to know about sloplibc. sdk/ has a sloplibc too, an older one, but
# nothing here uses it: sdk/sdk.mk sees sloplibc/library.mk (D-260 in Slopinux/slopinux).

# The version of the next release, only here. A release is the source of the library: a program
# pins the archive by its SHA-256. libsloplibc-ubsan.a is only for test programs, and an rlib
# works only with the rustc that made it.
RELEASE_VERSION := 0.1.1
RELEASE_LIBRARY := start.o libsloplibc.a libsloplibc-ubsan.a libsloplibc.rlib
RELEASE_SOURCES := LICENSE sloplibc/vars.mk sloplibc/library.mk sloplibc/objects.mk \
                   $(shell find sloplibc/arch sloplibc/include sloplibc/src sloplibc/rust \
                       -type f -name '*.[chS]' -o -type f -name '*.rs')

# The package is for C programs built on Slopinux: the same files at the same paths as in slopcc's
# package, which has them until slopcc depends on this one (D-261). recipe/ makes them with the slopcc
# that slopcc.release pins, not GCC (D-280), so a user who builds the recipe gets the same bytes.
RELEASE_RECIPE  := lib/start.o lib/libsloplibc.a \
                   $(patsubst sloplibc/%,%,$(shell find sloplibc/include -name '*.h' | LC_ALL=C sort))
UBSAN_PROGRAMS  := libc-test-ubsan malloc-debug-ubsan malloc-test-ubsan

# `make` builds the whole library, not only what the audited programs link.
ALL_TARGETS += $(RELEASE_LIBRARY:%=$(LIBDIR)/%)

# The whole libc-test with exactly the library that the package has.
LIBC_TEST_PACKAGE := $(BIN)/libc-test-package
$(LIBC_TEST_PACKAGE): $(LIBC_TEST_OBJS) $(RECIPE_TREE)/lib/start.o $(RECIPE_TREE)/lib/libsloplibc.a
	@mkdir -p $(@D)
	@$(BUILD_STEP) $(LOGS)/link-libc-test-package.log \
	    $(CC) $(LDFLAGS) -Wl,-Map=$@.map -Wl,--wrap=free -o $@ $^
	@$(BUILD_STEP) $(LOGS)/audit-libc-test-package.log $(PYTHON) $(ELF_AUDIT) --map $@.map $@

.PHONY: package-test
CHECK_TARGETS += package-test
package-test: $(LIBC_TEST_PACKAGE)
	@BUILD="$(BUILD)" LIBC_TEST_SUITES="slopcc=$<" scripts/tests/libc-test.sh

# The public headers, with GCC, Clang and the slopcc that makes the package.
HEADER_TEST_SLOPCC := $(BUILD)/slopcc-packages/packages/slopcc-bootstrap/payload/bin/slopcc
.PHONY: header-test
CHECK_TARGETS += header-test
header-test: $(LIBDIR)/start.o $(LIBDIR)/libsloplibc.a $(RECIPE_TREE)/lib/libsloplibc.a
	@BUILD="$(BUILD)" CC="$(CC)" CFLAGS="$(CFLAGS)" \
	    $(PYTHON) tests/sloplibc/header_test.py $(HEADER_TEST_SLOPCC)
