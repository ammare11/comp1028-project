
Tokenizer
- Located in Source/source-code/tokenizer.c and tokenizer.h
- Converts text to lowercase and handles punctuation
- Splits text into individual tokens
- Counts tokens for document length calculations
- Tested with empty inputs, punctuation and large documents

Chinese Segmentation
- Uses Forward Maximum Matching (FMM)
- Supports Chinese punctuation and Pinyin normalization
- Uses a limited predefined dictionary
- Full integration with the main search engine is still pending

Testing
- English tokenizer tests are in Source/test-runs/test_tokenizer.c
- Chinese tokenizer tests are in Source/test-runs/test_chinese2.c
- Both passed individual component testing

Cranfield Dataset
- Contains 1,400 documents and 225 queries
- Documents stored in Source/cranfield/docs/
- Document list stored in Source/cranfield/doclist.txt
- Queries stored in Source/cranfield/queries.tsv
- Relevance judgments stored in Source/cranfield/raw/cranqrel
- Converter located in Source/cranfield/cranfield_convert.c
- Query IDs corrected to 1–225 to match relevance judgments
- Verified 225 queries with 0 ID errors

Evaluation
- Located in Source/eval/evaluate.c
- Calculates Precision@5, Precision@10, Recall@10 and MRR
- Produces ranked results and per-query evaluation metrics
- Full integration testing is still pending

Chinese Hybrid Tokenizer
- Uses Forward Maximum Matching (FMM) with an external Chinese dictionary.
- Uses the Jieba dictionary for wider Chinese vocabulary coverage.
- Adds overlapping Chinese bigrams to support searching for words missing from the dictionary.
- Supports Chinese, English, Pinyin and mixed-language text.
- Dictionary stored in Source/data/chinese_words.txt.
- Hybrid tokenizer implemented in tokenize_multilingual_hybrid().
- Hybrid tokenization tests passed.

Stop-Word Detection
- Implemented is_stop_word() to identify common English stop words.
- Uses a fixed list of 34 words.
- Stop words: a, an, and, are, as, at, be, but, by, for, from, has, have, he, her, his, in, is, it, its, of, on, or, she, that, the, their, they, this, to, was, were, will, with.
- Returns 1 for stop words and 0 for other words.
- The original tokenize() function remains unchanged.
- Integration into indexing and query processing is handled separately.

Testing
- Hybrid dictionary and bigram tests passed.
- Stop-word tests and English regression tests must be confirmed before final submission.
- Full integration with main.c is still pending.

Chinese Dictionary Source
- Dictionary file: Source/data/chinese_words.txt
- Source: Jieba Chinese Word Segmentation
- Repository: https://github.com/fxsjy/jieba
- Original dictionary: https://github.com/fxsjy/jieba/blob/master/jieba/dict.txt
- License: MIT License
- Copyright: 2013 Sun Junyi
- The dictionary is used for Chinese FMM word matching.
- The project implements its own FMM and bigram tokenizer in C and does not use Jieba's segmentation algorithm.

Tools Used
- C11, GCC, VS Code, Git, GitHub and WSL Ubuntu
