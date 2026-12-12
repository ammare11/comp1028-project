# C Search Engine

A document search engine written in standard C for the COMP1028 group coursework (Autumn 2026), by team **Techgeeks**.

It loads a collection of text files, builds an **inverted index**, and ranks the documents that match a query with **BM25**. Every search is also run as a plain linear scan, so you can see how much time the index saves.

## Quick start

Run these commands from the main project folder. The program uses relative paths, so it must be started from here.

**macOS / Linux**

```
gcc -Wall -Wextra -std=c11 src/main.c src/benchmark.c ammar_inverted_index/index.c Source/source-code/tokenizer.c COMP1028-Search-Ranking/ranking/ranking.c COMP1028-Search-Ranking/bm25/bm25.c -lm -o search_engine
./search_engine
```

**Windows (MinGW)**

```
gcc -Wall -Wextra -std=c11 src/main.c src/benchmark.c ammar_inverted_index/index.c Source/source-code/tokenizer.c COMP1028-Search-Ranking/ranking/ranking.c COMP1028-Search-Ranking/bm25/bm25.c -lm -o search_engine.exe
search_engine.exe
```

**First search**

1. Type `1`, then press Enter to load the small example collection.
2. Type `2` to build the index.
3. Type `4`, then search for `apple AND banana`. The only result is doc3.

To try a real collection, type `Source/cranfield/doclist.txt` in step 1. It has 1,400 documents.

## Features

| Feature | What it does |
|---|---|
| Ranked search | Scores documents with BM25 and shows the top 10 with a short preview |
| AND / OR | `wing AND flutter` needs both words, `wing OR flutter` needs at least one |
| Stop words | Skips 34 common words such as "the" and "and" |
| Chinese text | Splits Chinese sentences into words using a dictionary and character pairs |
| Save and load | Stores the index in a file, so it doesn't have to be built again |
| Linear scan | Repeats every search without index-based scoring and compares the results and the time |
| Top words | Draws a bar chart of the most common words in a document |
| Reports | Adds the last search and its timing to a text file |

## Menu

| Option | Action | Needs |
|---|---|---|
| 1 | Load a collection | a list file with one document path per line |
| 2 | Build the index | option 1 |
| 3 | Show statistics | option 2 or 8 |
| 4 | Search | option 2 or 8 |
| 5 | View a document or its top words | option 1 or 8 (the top words also need an index) |
| 6 | Save the last search to a report | option 4 |
| 7 | Save the index | option 2 or 8 |
| 8 | Load the saved index | an index saved with option 7 |
| 9 | Exit | |

**Writing queries**

- With no operator, a document matches if it has **any** of the words.
- `AND` and `OR` must be in capitals. In lower case they are treated as ordinary stop words.
- `AND` and `OR` can't be mixed in the same query.

## How it works

```
text files
    |
    v
tokenizer         lower case, split into words
    |
    v
main program      skip stop words
    |
    v
inverted index    word -> list of (document, frequency)
    |
    v
BM25 + ranking    score each document, apply AND / OR, sort
    |
    v
top 10 results
```

A query goes through the same tokenizer as the documents, so `Renewable-Energy` and `renewable energy` give the same search.

## Project structure

| Path | Contents |
|---|---|
| `src/` | Main program, menu and timing |
| `ammar_inverted_index/` | Inverted index, with its own [README](ammar_inverted_index/README.md) |
| `Source/source-code/` | Tokenizer, stop words and Chinese word splitting |
| `Source/cranfield/` | Cranfield documents, queries and relevance judgments |
| `Source/eval/` | Program that measures search quality |
| `Source/data/` | Chinese dictionary |
| `COMP1028-Search-Ranking/` | BM25 scoring, AND / OR and ranking |
| `data/` | Small example collection, and where the saved index goes |
| `reports/` | Saved search reports |

More detail on the tokenizer and the dataset is in [Source/README.md](Source/README.md).

## Results

Measured on 11 December 2026 on a MacBook with Apple silicon. The times are averages per search.

| Collection | Documents | With the index | Linear scan | Speed-up |
|---|---|---|---|---|
| Cranfield | 1,400 | 2.05 ms | 148.7 ms | 73x |
| BBC Sport | 737 | 0.39 ms | 21.8 ms | 56x |
| 20 Newsgroups (subset) | 500 | 0.33 ms | 21.0 ms | 63x |

Search quality on the 225 Cranfield queries, measured without stop-word removal:

| P@5 | P@10 | Recall@10 | MRR | MAP@10 |
|---|---|---|---|---|
| 0.301 | 0.226 | 0.382 | 0.496 | 0.232 |

To measure the search quality again:

```
gcc -Wall -Wextra -std=c11 Source/eval/evaluate.c Source/source-code/tokenizer.c ammar_inverted_index/index.c COMP1028-Search-Ranking/ranking/ranking.c COMP1028-Search-Ranking/bm25/bm25.c -lm -o evaluate
./evaluate
```

## Tests

Each module has its own test program. Run these from the main project folder:

```
gcc -std=c11 ammar_inverted_index/test_index.c ammar_inverted_index/index.c -o test_index
./test_index

gcc -std=c11 COMP1028-Search-Ranking/ranking/test_ranking.c COMP1028-Search-Ranking/ranking/ranking.c COMP1028-Search-Ranking/bm25/bm25.c ammar_inverted_index/index.c Source/source-code/tokenizer.c -lm -o test_ranking
./test_ranking

gcc -std=c11 COMP1028-Search-Ranking/bm25/test_bm25.c COMP1028-Search-Ranking/bm25/bm25.c -lm -o test_bm25
./test_bm25

gcc -std=c11 Source/test-runs/test_tokenizer.c Source/source-code/tokenizer.c -o test_tokenizer
./test_tokenizer
```

The stop-word and Chinese tests in `Source/test-runs/` are compiled the same way as `test_tokenizer.c`.

## Known limitations

- Building the index slows down on large collections, because each word is looked up in a linked list. A hash table would fix this.
- A symbol such as `£` stays attached to its number, so `40m` does not find `£40m`.
- `AND` can miss a Chinese document when the search word is part of a longer dictionary word.
- Misspelled words are not corrected.

## Team

| Member | Part |
|---|---|
| Jeremy Liew Kai Lun | Tokenizer, stop words, Chinese word splitting, Cranfield data and evaluation |
| Ammar Bassem Elsayed Ahmed Abdelrahman Ghanem | Inverted index, saving and loading the index |
| Ang Ly Peng (Ben) | BM25, ranking, AND / OR |
| Aung Kaung Myat (Karon), team leader | Main program, integration, linear scan and timing |

## Credits

- The Chinese dictionary in `Source/data/chinese_words.txt` comes from the [Jieba](https://github.com/fxsjy/jieba) project.
- `Source/cranfield/` contains the Cranfield collection, a standard test set for search engines.

