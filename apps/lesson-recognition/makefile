# The lesson about recognition: docs-recognition/lesson, a page that runs libs/facerec in the browser.
#	make test	tests what it asks, also with the Python of the browser. Needs numpy, pillow and node
# The page itself is made with the site: mkdocs serve -f mkdocs-recognition.yml. See page_files.py

PYTHON ?= python3

test:
	$(PYTHON) -m unittest discover -s tests

clean:
	rm -rf build

.PHONY: test clean
