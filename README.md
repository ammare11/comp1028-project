# comp1028-project
our group project for the first year 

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

Tools Used
- C11, GCC, VS Code, Git, GitHub and WSL Ubuntu
