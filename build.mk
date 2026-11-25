BUILD_DIRS=$(BUILD) \
		   $(BUILD)/bin \
		   $(OBJ_DIR)

TARGET=$(BUILD)/bin/semf-cli
# MAN_PAGE=$(PWD)/doc/semf-cli.man
PREFIX?=/usr

SUBDIRS=$(shell cd $(PWD)/src && find * -type d)
MKSUBDIRS=$(addprefix $(OBJ_DIR)/, $(SUBDIRS))
SRCS=$(shell cd $(PWD)/src && find * -type f -name '*.c')
OBJS=$(addprefix $(OBJ_DIR)/, $(SRCS:.c=.o))

.PHONY: build
build: $(BUILD_DIRS) $(TARGET)

.PHONY: install
install:
	mkdir -p $(PREFIX)/bin $(PREFIX)/share/man/man1
	cp $(TARGET) $(PREFIX)/bin
	# gzip -c $(MAN_PAGE) > $(PREFIX)/share/man/man1/semf-cli.1.gz

# Templates
define make_build_dir
$(1):
	mkdir -p $$@
endef

define mk_subdir
$(OBJ_DIR)/$(1): $(BUILD)
	mkdir -p $$@
endef

define compile_subdir
$(OBJ_DIR)/$(1)%.o: $(PWD)/src/$(1)%.c $(MKSUBDIRS)
	$$(CC) $$(CFLAGS) -c -o $$@ $$<
endef

# Build directory rules
$(foreach build_dir, $(BUILD_DIRS), \
	$(eval $(call make_build_dir,$(build_dir))))

$(TARGET): $(BUILD) $(OBJS)
	$(CC) -o $@ $(OBJS) $(LDFLAGS)

# Build root
$(eval $(call compile_subdir,))

# Build subdirectories
$(foreach subdir, $(SUBDIRS), $(eval $(call mk_subdir,$(subdir))))
$(foreach subdir, $(SUBDIRS), $(eval $(call compile_subdir,$(subdir))))
