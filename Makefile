CXXFLAGS ?= -O2

pohreb: pohreb.cpp
	$(CXX) $(CXXFLAGS) pohreb.cpp -o pohreb $$(fltk-config --cxxflags --ldflags)

install: pohreb
	install -Dm755 pohreb $(HOME)/.local/bin/pohreb

clean:
	rm -f pohreb

.PHONY: install clean
