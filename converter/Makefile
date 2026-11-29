JAVAC = jikes

all: zipDB.exe ucc2greekkeys.exe BibleConverter.class \
palmbible/compress/CompressFilteredNode.class \
palmbible/compress/CompressNode.class \
palmbible/compress/CompressSortedNode.class palmbible/compress/Compressor.class palmbible/data/Info.class palmbible/gui/AboutDialog.class palmbible/gui/MainFrame.class palmbible/output/GenericDoc.class palmbible/output/HTMLDoc.class palmbible/output/MoNoonDoc.class palmbible/output/PDBDoc.class palmbible/output/PlainDoc.class palmbible/output/RTFDoc.class palmbible/output/THMLDoc.class palmbible/parser/BibleChecker.class palmbible/parser/BibleDoc.class palmbible/parser/Book.class palmbible/parser/Chapter.class palmbible/parser/Parser.class palmbible/parser/ParserException.class palmbible/parser/ParserInfo.class palmbible/parser/Tag.class palmbible/parser/Token.class palmbible/parser/Tokenizer.class palmbible/parser/Verse.class palmbible/parser/WordRecorder.class palmbible/pdbfile/BookIndexRecord.class palmbible/pdbfile/BookRecord.class palmbible/pdbfile/BookRecords.class palmbible/pdbfile/PDBFile.class palmbible/pdbfile/PDBRecord.class palmbible/pdbfile/VersionInfoRecord.class palmbible/pdbfile/WordIndexRecord.class palmbible/pdbfile/WordRecord.class palmbible/pdbfile/WordRecords.class palmbible/util/ByteBuffer.class palmbible/util/CommandLine.class palmbible/util/ShortShifter.class palmbible/util/Template.class palmbible/util/TreeNode.class

%.class: %.java
	$(JAVAC) $*.java

ucc2greekkeys.exe: ucc2greekkeys.c
	gcc -O2 -o ucc2greekkeys ucc2greekkeys.c

zipDB.exe: zipDB.c
	cl -DWINDOWS -O2 zlibstat.lib zipDB.c kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib ws2_32.lib libc.lib /link 

