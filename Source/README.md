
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
- The main program uses the hybrid version below, with a much larger dictionary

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
- Calculates Precision@5, Precision@10, Recall@10, MRR and MAP@10
- Produces ranked results and per-query evaluation metrics
- Run on all 225 Cranfield queries: P@5 0.301, P@10 0.226, Recall@10 0.382, MRR 0.496, MAP@10 0.232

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
- src/main.c uses it to skip stop words when indexing and searching.

Testing
- Hybrid dictionary and bigram tests passed.
- Stop-word tests and English tokenizer tests passed.
- src/main.c uses tokenize_multilingual_hybrid() for both documents and queries.

Tools Used
- C11, GCC, VS Code, Git, GitHub and WSL Ubuntu
