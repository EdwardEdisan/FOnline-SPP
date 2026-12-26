DIR_OUT = Release
EXTENSIONS = \
    client_parameters \
    client_utils \
    MapperUtils

all:
	@for dir in $(EXTENSIONS); do $(MAKE) -C $$dir; done

clean:
	@for dir in $(EXTENSIONS); do $(MAKE) -C $$dir $@; done
	rm -rf $(DIR_OUT)

again: clean all

copy: all
	mkdir -p ../../build/legacy-scripts
	cp $(addprefix $(DIR_OUT)/,$(addsuffix .so,$(EXTENSIONS))) ../../build/legacy-scripts
