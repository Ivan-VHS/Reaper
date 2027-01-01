.PHONY: test examples install bridge clean

PYTHON ?= python3
CMAKE ?= cmake

install:
	$(PYTHON) -m pip install .

test:
	$(PYTHON) -m unittest discover -s tests -v

examples:
	$(PYTHON) -m rilc check examples/add.ril
	$(PYTHON) -m rilc build examples/add.ril --emit exe -o build/ril-add
	./build/ril-add

bridge:
	$(CMAKE) -S integration/reaper -B build/reaper-ril-bridge
	$(CMAKE) --build build/reaper-ril-bridge --config Release

clean:
	rm -rf build dist *.egg-info rilc/__pycache__ tests/__pycache__ integration/reaper/__pycache__
