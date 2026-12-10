# comp1028-project
our group project for the first year 

## Engineering Log

| Commit | Work |
| --- | --- |
| de3ab39 | Copied Ammar's index files into the search branch for integration |
| 773b11d | Copied Ammar's index files into the search branch for integration |
| 49ea7c8 | Copied/moved Ammar's index files into the search branch for integration |

## Implemented Features

| Feature | Operators |
| --- | --- |
| Boolean | AND, OR |

## AI Log

### AI-003

Actual test inputs and results:

- Inverted-index test: initialized an empty index, added `apple`/`mango` in doc 1, `banana`/`orange` in doc 2, and additional occurrences in docs 2-3. Results: 4 unique terms, 7 postings, and 9 total words; `apple` returned `doc1(1)` and `doc3(2)`, while `kiwi` was absent.
- Inverted-index edge tests: 5 occurrences of `cat` in doc 1 produced 1 term, 1 posting, and frequency 5; `dog` in docs 1-5 produced 1 term and 5 postings; an empty index had 0 terms and 0 postings; buffer reuse preserved both `mango` and `apple`.
- BM25 test: 4 documents, document frequency 2, term frequency 3, document length 5, average length 3.0 produced IDF `0.6931` and score `0.9531`.
- Boolean ranking test: `apple AND banana` returned only doc 3; `apple OR banana` returned docs 3, 2, and 1; `mango AND orange` returned no results. The assertion suite passed with `PASS: Top-N ranking test` and `PASS: Boolean AND filtering`.
