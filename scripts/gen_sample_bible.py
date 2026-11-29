#!/usr/bin/env python3
"""Generate a minimal public-domain KJV sample Bible PDB for testing Palm Bible+.

Produces an uncompressed, byte-unshifted Palm Bible+ database (type 'bibl',
creator 'PPBL') containing Genesis 1, Psalm 23, and John 1 from the public-domain
King James Version so developers can launch and test Palm Bible+ in PumpkinOS
without needing to source external Bible PDB files.
"""
import os
import struct
import sys
import time


PALM_EPOCH_OFFSET = 2082844800  # Seconds between 1904-01-01 and 1970-01-01
BYTE_UNSHIFTED = 0x02

SAMPLE_BOOKS = [
    (
        10,
        "Gen",
        "Genesis",
        [
            [
                "In the beginning God created the heaven and the earth.",
                "And the earth was without form, and void; and darkness was upon the face of the deep. And the Spirit of God moved upon the face of the waters.",
                "And God said, Let there be light: and there was light.",
                "And God saw the light, that it was good: and God divided the light from the darkness.",
                "And God called the light Day, and the darkness he called Night. And the evening and the morning were the first day.",
                "And God said, Let there be a firmament in the midst of the waters, and let it divide the waters from the waters.",
                "And God made the firmament, and divided the waters which were under the firmament from the waters which were above the firmament: and it was so.",
                "And God called the firmament Heaven. And the evening and the morning were the second day.",
                "And God said, Let the waters under the heaven be gathered together unto one place, and let the dry land appear: and it was so.",
                "And God called the dry land Earth; and the gathering together of the waters called he Seas: and God saw that it was good.",
            ]
        ],
    ),
    (
        230,
        "Psa",
        "Psalms",
        [
            [
                "The LORD is my shepherd; I shall not want.",
                "He maketh me to lie down in green pastures: he leadeth me beside the still waters.",
                "He restoreth my soul: he leadeth me in the paths of righteousness for his name's sake.",
                "Yea, though I walk through the valley of the shadow of death, I will fear no evil: for thou art with me; thy rod and thy staff they comfort me.",
                "Thou preparest a table before me in the presence of mine enemies: thou anointest my head with oil; my cup runneth over.",
                "Surely goodness and mercy shall follow me all the days of my life: and I will dwell in the house of the LORD for ever.",
            ]
        ],
    ),
    (
        500,
        "John",
        "John",
        [
            [
                "In the beginning was the Word, and the Word was with God, and the Word was God.",
                "The same was in the beginning with God.",
                "All things were made by him; and without him was not any thing made that was made.",
                "In him was life; and the life was the light of men.",
                "And the light shineth in darkness; and the darkness comprehended it not.",
            ]
        ],
    ),
]


def pad_ascii(text, length):
    raw = text.encode("ascii", errors="replace")[: length - 1]
    return raw + b"\x00" * (length - len(raw))


def build_pdb_bytes(records, db_name, db_type=b"bibl", creator=b"PPBL"):
    now = int(time.time()) + PALM_EPOCH_OFFSET
    num_recs = len(records)
    header = struct.pack(
        ">32sHHIIIIII4s4sIIH",
        pad_ascii(db_name, 32),
        0x0018,  # dmHdrAttrBackup | dmHdrAttrResetAfterInstall-free standard PDB attrs
        1,       # version
        now,     # creationDate
        now,     # modificationDate
        0,       # lastBackupDate
        0,       # modificationNumber
        0,       # appInfoID
        0,       # sortInfoID
        db_type,
        creator,
        0,       # uniqueIDSeed
        0,       # nextRecordListID
        num_recs,
    )
    offset = 78 + num_recs * 8 + 2
    entries = []
    for idx, rec in enumerate(records):
        entries.append(struct.pack(">IBBBB", offset, 0, (idx >> 16) & 0xFF, (idx >> 8) & 0xFF, idx & 0xFF))
        offset += len(rec)
    return header + b"".join(entries) + b"\x00\x00" + b"".join(records)


def build_sample_bible(out_path):
    # Collect unique whitespace-delimited words
    vocab_set = set()
    for _, _, _, chapters in SAMPLE_BOOKS:
        for ch in chapters:
            for verse in ch:
                for token in verse.split():
                    vocab_set.add(token)

    # Sort by (length, lex) so WordIndexRecord groups words of equal length
    words = sorted(vocab_set, key=lambda w: (len(w), w))
    word_to_id = {w: i + 1 for i, w in enumerate(words)}

    # Build WordIndexRecord and single WordRecord
    groups = []
    for w in words:
        wlen = len(w)
        if not groups or groups[-1][0] != wlen:
            groups.append([wlen, 1])
        else:
            groups[-1][1] += 1

    word_index_rec = bytearray(struct.pack(">H", len(groups)))
    for wlen, count in groups:
        word_index_rec.extend(struct.pack(">HHH", wlen, count, 0))
    word_data_rec = b"".join(w.encode("ascii") for w in words)

    # Build per-book index & data records
    book_entries = []
    book_records_flat = []
    next_rec_idx = 3  # 0=VersionInfo, 1=WordIndex, 2=WordData

    for book_num, short_name, long_name, chapters in SAMPLE_BOOKS:
        book_idx_rec_no = next_rec_idx
        book_data = bytearray()
        total_chapters = len(chapters)

        cum_verses = []
        chapter_char_offsets = []
        verse_char_offsets = []
        total_verse_acc = 0
        total_chapter_word_acc = 0

        for ch in chapters:
            chapter_char_offsets.append(total_chapter_word_acc)
            total_verse_acc += len(ch)
            cum_verses.append(total_verse_acc)

            verse_word_acc = 0
            for verse in ch:
                tokens = verse.split()
                for tok in tokens:
                    book_data.extend(struct.pack(">H", word_to_id[tok]))
                verse_word_acc += len(tokens)
                verse_char_offsets.append(verse_word_acc)
            total_chapter_word_acc += verse_word_acc

        book_index_rec = bytearray(struct.pack(">H", total_chapters))
        for cv in cum_verses:
            book_index_rec.extend(struct.pack(">H", cv))
        for co in chapter_char_offsets:
            book_index_rec.extend(struct.pack(">I", co))
        for vo in verse_char_offsets:
            book_index_rec.extend(struct.pack(">H", vo))

        book_entries.append((book_num, book_idx_rec_no, 1, short_name, long_name))
        book_records_flat.append(bytes(book_index_rec))
        book_records_flat.append(bytes(book_data))
        next_rec_idx += 2

    # Build VersionInfoRecord (record 0)
    ver_rec = bytearray()
    ver_rec.extend(pad_ascii("KJV Sample", 16))
    ver_rec.extend(pad_ascii("King James Version (Sample: Genesis 1, Psalm 23, John 1 - Public Domain)", 128))
    ver_rec.extend(struct.pack(">BBHHH", ord(" "), BYTE_UNSHIFTED, 1, 1, len(book_entries)))
    for book_num, book_idx, total_book_rec, short_name, long_name in book_entries:
        ver_rec.extend(struct.pack(">HHH", book_num, book_idx, total_book_rec))
        ver_rec.extend(pad_ascii(short_name, 8))
        ver_rec.extend(pad_ascii(long_name, 32))

    all_records = [bytes(ver_rec), bytes(word_index_rec), word_data_rec] + book_records_flat
    pdb_bytes = build_pdb_bytes(all_records, "KJV Sample")

    os.makedirs(os.path.dirname(os.path.abspath(out_path)), exist_ok=True)
    with open(out_path, "wb") as f:
        f.write(pdb_bytes)
    print(f"Generated {out_path} ({len(pdb_bytes)} bytes, {len(words)} words, {len(book_entries)} books)")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        print(f"Usage: {sys.argv[0]} <output.pdb>", file=sys.stderr)
        sys.exit(1)
    build_sample_bible(sys.argv[1])
