# Inverted Index (Member 2, Ammar)

This folder holds the **inverted index**, the part of the project that remembers **which words appear in which documents, and how many times**. Jeremy's tokenizer (Member 1) puts words into it, and Ben's search (Member 3) reads words out of it.

| File | What is inside |
|---|---|
| `index.h` | the structs and the 8 functions you can call. **This is the only file you need to `#include`** |
| `index.c` | the code of those functions |
| `test_index.c` | tests for every function (see [Testing](#testing)) |
| `test/doc1.txt` … `doc3.txt` | small example documents used in the tests |

---

## 1. The idea

A normal document says *"doc3 contains apple, banana, apple, orange"*.
An **inverted** index turns that around: *"apple is in doc1 (1 time) and doc3 (2 times)"*.

Example with the 3 test documents:

```
doc1: apple mango
doc2: banana orange banana
doc3: apple banana apple orange
```

The index built from them:

```
apple  → [doc1, 1] → [doc3, 2]
mango  → [doc1, 1]
banana → [doc2, 2] → [doc3, 1]
orange → [doc2, 1] → [doc3, 1]
```

Words used in this README:

| Word | Meaning | In the example |
|---|---|---|
| **term** | one unique word | 4 terms |
| **posting** | one box saying "this term is in this document, N times" | 7 postings |
| **frequency** | how many times the term appears in that one document | apple in doc3 = 2 |
| **posting list** | all the postings of one term, linked together | apple's list has 2 boxes |
| **total words** | every word read, repeats included (= all frequencies added up) | 9 |

---

## 2. How it is stored

Everything is built from **linked lists**. Every box is made with `malloc`.

```
Index
 ├─ term_count    = 4
 ├─ posting_count = 7
 └─ terms ──► [Term orange] ──► [Term banana] ──► [Term mango] ──► [Term apple] ──► NULL
                  │                 │                 │                 │
               postings          postings          postings          postings
                  ▼                 ▼                 ▼                 ▼
              [doc2,1]          [doc2,2]          [doc1,1]          [doc1,1]
                  ▼                 ▼                 ▼                 ▼
              [doc3,1]          [doc3,1]            NULL            [doc3,2]
                  ▼                 ▼                                   ▼
                NULL              NULL                                NULL
```

The three structs in `index.h`:

```c
typedef struct Posting {
    int document_id;         // which document
    int frequency;           // how many times the word is in that document
    struct Posting *next;    // next posting of the same word (or NULL)
} Posting;

typedef struct Term {
    char *word;              // the index's OWN copy of the word
    Posting *postings;       // first posting of this word
    struct Term *next;       // next term (or NULL)
} Term;

typedef struct {
    Term *terms;             // first term
    int term_count;          // number of unique terms
    int posting_count;       // number of postings
} Index;
```

Two ordering rules to know:

- **New terms go at the start** of the term list. That's why `orange` (the last new word) is first above. The term list is **not** alphabetical.
- **New postings go at the end** of a term's posting list, so **document IDs are always in increasing order** (doc1 before doc3). Member 3 (Ben) can rely on this.

---

## 3. The functions

| Function | Who uses it | What it does |
|---|---|---|
| `Index *create_index(void)` | Member 4 (Karon, `main`) | makes a new, empty index. Returns `NULL` if there is no memory |
| `void add_occurrence(Index *index, const char *word, int document_id)` | Member 1 (Jeremy) | records **one** word from **one** document |
| `Posting *get_postings(const Index *index, const char *word)` | Member 3 (Ben) | gives the posting list of a word, or `NULL` if no document has it |
| `Term *find_term(const Index *index, const char *word)` | anyone (mostly used inside) | gives the whole term (word + postings), or `NULL` |
| `void print_index_statistics(const Index *index)` | Member 4 (Karon) | prints unique terms, postings and total words |
| `void free_index(Index *index)` | Member 4 (Karon, `main`) | frees **all** memory of the index. Call it once, at the end |
| `int save_index(const Index *index, const char *filename)` | Member 4 (Karon, `main`) | writes the index to a text file. Returns 1 if it worked, 0 if not |
| `Index *load_index(const char *filename)` | Member 4 (Karon, `main`) | reads the file back into a new index, or returns `NULL` if the file is missing or wrong |

### What `add_occurrence` does inside

```
find the word
 ├─ not found → make a new term (at the start of the term list)
 │              give it a posting [document_id, 1]
 │              term_count++, posting_count++
 └─ found     → look at its LAST posting
                 ├─ same document_id → frequency++
                 └─ new document_id  → add a new posting [document_id, 1] at the end
                                       posting_count++
```

### Statistics output

```
Unique terms:   4
Postings:       7
Total words:    9
```

`term_count` and `posting_count` are kept up to date by `add_occurrence`, so reading them is instant. Total words is found by walking the whole index and adding up every frequency.

---

## 4. Rules for using the index ⚠️

**Please read these, especially Member 1 (Jeremy).**

1. **Give one whole document before starting the next one.**
   Send every word of doc1, then every word of doc2, and so on. Do **not** mix them (doc1, doc2, doc1…).
   *Why:* to stay fast, `add_occurrence` only checks the **last** posting of a word. If documents are mixed, the same document gets two postings and the counts are wrong.

2. **Give clean words**, lowercase with punctuation removed. The index compares words exactly (`strcmp`), so `"Apple"` and `"apple"` would be **two different terms**.

3. **You can reuse your word buffer.** `add_occurrence` makes its **own copy** of the word (`malloc` + `strcpy`), so it's safe to overwrite your `char` array with the next word straight away. (Test 5 checks this.)

4. **Don't free anything you got from the index.** The postings returned by `get_postings` and the terms returned by `find_term` belong to the index. Only read them. `free_index` frees everything at the end.

5. **Don't change the lists** returned by `get_postings` or `find_term` (no editing `next`, `frequency` and so on). Only read them.

6. **After `free_index(index)`, don't use `index` any more.** Set it to `NULL` if you want to be safe.

---

## 5. Example: how each member uses it

```c
#include <stdio.h>
#include "index.h"

int main(void) {
    // Member 4 (Karon): create the index
    Index *index = create_index();
    if (index == NULL) {
        printf("out of memory\n");
        return 1;
    }

    // Member 1 (Jeremy): add every word, one whole document at a time
    add_occurrence(index, "apple", 1);
    add_occurrence(index, "mango", 1);
    add_occurrence(index, "banana", 2);
    add_occurrence(index, "orange", 2);
    add_occurrence(index, "banana", 2);

    // Member 3 (Ben): look up a word and walk its posting list
    Posting *p = get_postings(index, "banana");
    if (p == NULL) {
        printf("banana is not in any document\n");
    }
    while (p != NULL) {
        printf("doc%d appears %d times\n", p->document_id, p->frequency);
        p = p->next;
    }

    // Member 4 (Karon): statistics, then clean up
    print_index_statistics(index);
    free_index(index);
    index = NULL;
    return 0;
}
```

Output:

```
doc2 appears 2 times
Unique terms:   4
Postings:       4
Total words:    5
```

**Member 3 (Ben), note:** always check `get_postings` for `NULL` before using `->`. A word that isn't in any document returns `NULL`, and `NULL->document_id` crashes the program.

---

## 6. BM25: who gives what

Ben's search (Member 3) ranks documents with **BM25**. BM25 needs 5 values. Here is who provides each one:

| BM25 needs | Meaning | Comes from |
|---|---|---|
| **tf** | how many times the word is in one document | the index: `frequency` in each posting |
| **df** | how many documents contain the word | the index: count the postings of the word (see below) |
| **N** | total number of documents | Jeremy's tokenizer (Member 1) |
| **document length** | number of words in each document | Jeremy's tokenizer (Member 1) |
| **average document length** | all document lengths ÷ N | Jeremy's tokenizer (Member 1), or Ben from the lengths |

Getting **tf** and **df** for one word:

```c
Posting *p = get_postings(index, "banana");
int df = 0;
while (p != NULL) {
    int tf = p->frequency;     // tf for document p->document_id
    // ... use tf in the BM25 score of p->document_id ...
    df++;
    p = p->next;
}
// df = number of documents that contain "banana"
```

(df is only known after the whole list has been walked. If you need it first, walk the list once to count, then a second time to score.)

---

## 7. Compiling

Add `index.c` to your compile command and `#include "index.h"` in your file:

```
gcc -Wall -g index.c your_file.c -o program
```

⚠️ `index.c` also has 3 helper functions: `copy_word`, `create_posting` and `create_term`. **Don't create functions with these names in your own files**, or the linker will fail with `duplicate symbol`. If that happens, tell me and I'll rename them.

---

## 8. Testing

Run the tests:

```
cd ammar_inverted_index
gcc -Wall -g -fsanitize=address index.c test_index.c -o test_index
./test_index
```

`-fsanitize=address` (AddressSanitizer) stops the program and reports any memory error (use after free, double free, reading outside a box).

| Test | What it checks | Expected |
|---|---|---|
| 1 | the 3 test documents | 4 terms, 7 postings, apple → doc1(1) doc3(2), "kiwi" → NULL |
| 2 | `cat` 5 times in doc1 | 1 term, 1 posting, frequency 5 |
| 3 | `dog` once in doc1 … doc5 | 1 term, 5 postings, in order doc1 … doc5 |
| 4 | an empty index | 0 terms, 0 postings, no crash in `free_index` |
| 5 | the same `char` buffer reused for 2 words | both words kept correctly (own copy works) |
| 6 | save the index, then load it back | the same index, and a missing file → NULL |

All tests pass with no AddressSanitizer errors.

---

## 9. Limitations (good to discuss in the report)

| Limitation | Why | Possible improvement |
|---|---|---|
| Looking up a word is **slow on big corpora** | `find_term` checks the terms one by one (linear search). With thousands of unique words, every `add_occurrence` walks a long list | a **hash table**, or a sorted array with **binary search** (both are advanced options in the spec) |
| Documents must come **in order** | only the last posting is checked (rule 1) | check the whole posting list (slower) |
| Words are **case-sensitive** | `strcmp` compares exactly | Member 1 (Jeremy) already lowercases words |
| Term list is **not alphabetical** | new terms go at the start, which is simplest and fastest | sort before printing, or insert in order |
| If `malloc` fails, `add_occurrence` **skips the word silently** | the function returns `void` | return an error code |
| A word longer than 1,023 letters **can't be loaded back** | `load_index` reads each word into a fixed array | save the length of each word first |

---

*Written by Ammar (Member 2). Questions about the index → ask me.*
