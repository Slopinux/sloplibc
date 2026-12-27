# What sdk/component.mk has to know about sloplibc. sdk/ has a sloplibc too, an older one, but
# nothing here uses it: sdk/sdk.mk sees sloplibc/library.mk (D-260 in Slopinux/slopinux).

# The version of the next release, only here. A release is the source of the library: a program
# pins the archive by its SHA-256. libsloplibc-ubsan.a is only for test programs, and an rlib
# works only with the rustc that made it.
RELEASE_VERSION := 0.1.0
RELEASE_LIBRARY := start.o libsloplibc.a libsloplibc-ubsan.a libsloplibc.rlib
RELEASE_SOURCES := LICENSE sloplibc/vars.mk sloplibc/library.mk sloplibc/objects.mk \
                   $(shell find sloplibc/arch sloplibc/include sloplibc/src sloplibc/rust \
                       -type f -name '*.[chS]' -o -type f -name '*.rs')

# The package is for C programs built on Slopinux: the same files at the same paths as in slopcc's
# package, which has them until slopcc depends on this one (D-261). slopcc compiles them, not GCC
# (D-266), and by the recipe itself, so that a user who builds the recipe gets the same bytes.
PACKAGE       := $(BUILD)/package
PACKAGE_FILES := lib/start.o lib/libsloplibc.a \
                 $(patsubst sloplibc/%,%,$(shell find sloplibc/include -name '*.h' | LC_ALL=C sort))
RELEASE_PACKAGE := $(foreach file,$(PACKAGE_FILES),$(file)=build/package/tree/$(file))
UBSAN_PROGRAMS  := libc-test-ubsan malloc-debug-ubsan malloc-test-ubsan

# `make` builds the whole library, not only what the audited programs link.
ALL_TARGETS += $(RELEASE_LIBRARY:%=$(LIBDIR)/%)

# slopcc.release is one line, the SHA-256 and the URL of what a release of slopcc published. Its
# starting package has the tools that the recipe asks for. It is no NAME.lock, which would be the
# source of a library.
SLOPCC_RELEASE := build/slopcc-release
$(SLOPCC_RELEASE)/.unpacked: slopcc.release
	@$(call ONE_LINE,$<) || { echo "$< is not one line with a SHA-256 and an https address" >&2; exit 1; }
	@set -eu; read -r sum url <$< || [ -n "$$url" ]; file=build/slopcc-release.tar; mkdir -p build; \
	if ! echo "$$sum  $$file" | sha256sum --check --strict --status 2>/dev/null; then $(GET); fi; \
	rm -rf $(@D); mkdir $(@D); tar -xmf "$$file" -C $(@D) --strip-components=1
	@cd $(@D)/slopcc-bootstrap && sha256sum --check --strict --quiet SHA256SUMS
	@touch $@

$(PACKAGE)/.built: $(SLOPCC_RELEASE)/.unpacked recipe/build.sh.in scripts/run-recipe.py $(RELEASE_SOURCES)
	@$(PYTHON) scripts/run-recipe.py $(PACKAGE) $(SLOPCC_RELEASE)/slopcc-bootstrap/tree/payload \
	    --sources $(RELEASE_SOURCES) --files $(PACKAGE_FILES)
	@touch $@
$(PACKAGE_FILES:%=$(PACKAGE)/tree/%): $(PACKAGE)/.built ;

# The whole libc-test with exactly the library that the package has.
LIBC_TEST_PACKAGE := $(BIN)/libc-test-package
$(LIBC_TEST_PACKAGE): $(LIBC_TEST_OBJS) $(PACKAGE)/tree/lib/start.o $(PACKAGE)/tree/lib/libsloplibc.a
	@mkdir -p $(@D)
	@$(BUILD_STEP) $(LOGS)/link-libc-test-package.log \
	    $(CC) $(LDFLAGS) -Wl,-Map=$@.map -Wl,--wrap=free -o $@ $^
	@$(BUILD_STEP) $(LOGS)/audit-libc-test-package.log $(PYTHON) $(ELF_AUDIT) --map $@.map $@

.PHONY: package-test run-recipe-test
CHECK_TARGETS += package-test run-recipe-test
run-recipe-test: sdk/component.mk
	@BUILD="$(BUILD)" $(PYTHON) -B tests/sloplibc/run_recipe_test.py
package-test: $(LIBC_TEST_PACKAGE)
	@BUILD="$(BUILD)" LIBC_TEST_SUITES="slopcc=$<" scripts/tests/libc-test.sh
