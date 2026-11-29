.PHONY: build install uninstall check clean

PREFIX ?= $(HOME)/.local
CFLAGS := -O2 -Wall -Wextra -std=c11
LDFLAGS := -framework CoreFoundation
TARGET := -mmacosx-version-min=12.0

# Builds bin/anthraptic for Apple Silicon and Intel.
build: bin/anthraptic

bin/anthraptic: src/anthraptic.c
	@mkdir -p bin .build
	clang $(CFLAGS) $(TARGET) -arch arm64 $(LDFLAGS) -o .build/anthraptic-arm64 $<
	clang $(CFLAGS) $(TARGET) -arch x86_64 $(LDFLAGS) -o .build/anthraptic-x86_64 $<
	@rm -f $@
	lipo -create .build/anthraptic-arm64 .build/anthraptic-x86_64 -output $@
	codesign --sign - --force $@

# Adds anthraptic to ~/.local/bin, so it runs from any folder.
# Deletes the old copy first: macOS kills a signed program overwritten in place.
install: build
	@mkdir -p $(PREFIX)/bin
	@rm -f $(PREFIX)/bin/anthraptic
	cp bin/anthraptic $(PREFIX)/bin/anthraptic

# Removes anthraptic from ~/.local/bin.
uninstall:
	rm -f $(PREFIX)/bin/anthraptic

# Checks the hook script, the program and the plugin files.
check: build
	sh -n hooks/play.sh
	bin/anthraptic list > /dev/null
	claude plugin validate .

# Deletes the build files.
clean:
	rm -rf .build
