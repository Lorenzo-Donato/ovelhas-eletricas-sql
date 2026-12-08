#include "campanha/ingles/textos.hpp"

const DistritoIngles& oficinaEmIngles() {
    static constexpr DistritoIngles distrito{{
        {"A pen that stands up to use", "Íris lifts a freshly welded gate. “The last spreadsheet gave me a pen that could hold minus two sheep.”",
         "So far you have read data with SELECT. DDL, the data definition language, changes the structure of the database: CREATE TABLE creates a table, ALTER TABLE changes one and DROP TABLE removes it. These commands return no rows, so this room checks your work with /check. "
         "In CREATE TABLE, the columns go inside parentheses, separated by commas, each written as name type constraints. The type says what the column holds: text for text and integer for whole numbers. "
         "Constraints are rules the database enforces on every INSERT and UPDATE. PRIMARY KEY identifies each row and rejects duplicates and NULL. NOT NULL requires a value. CHECK (condition) rejects a row when the condition is false: with CHECK (capacity > 0), an INSERT with capacity -2 fails. A NULL passes a CHECK, which is why CHECK usually comes with NOT NULL.",
         "Create pens with code text as its primary key and a required integer capacity with CHECK requiring a value above zero. Run /check.",
         "Put constraints after the types. Use code text PRIMARY KEY and capacity integer NOT NULL CHECK (...).",
         "Íris tests both pens. For the first time, the wrong gate refuses to close.", "The workshop starts empty."},
        {"Pencils down, gates open", "Íris wants every new pen to start open unless the card says otherwise, and wants the database itself to number each pen.",
         "DEFAULT supplies a value when INSERT omits a column. NOT NULL determines whether a row can store NULL there. "
         "For the id, the recommended PostgreSQL practice is id bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY. bigint stores 8-byte integers, up to about 9.2 quintillion; integer stops near 2.1 billion, a limit a busy table can reach. "
         "GENERATED ... AS IDENTITY makes the database number the rows: INSERT leaves the id out and gets 1, 2, 3... ALWAYS rejects a hand-written id unless you use OVERRIDING SYSTEM VALUE; BY DEFAULT would accept it. "
         "serial and bigserial do something similar, but they are the old way: they create a separate sequence, with its own owner and permissions. "
         "text is still right for natural keys, like the pen code, which come from the real world; here it stays required and unique (NOT NULL UNIQUE) but is no longer the key. "
         "Two names often cause confusion: LONG does not exist in PostgreSQL (it is an Oracle type), and SERIALIZABLE is a transaction isolation level, not a column type.",
         "Create pens with an id bigint always generated as identity and primary key, required unique code text, a required positive integer capacity, and required text opening with default 'open'. Run /check.",
         "Start with id bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY. Then use code text NOT NULL UNIQUE, CHECK (capacity > 0) and opening text NOT NULL DEFAULT 'open'.", {}, "The workshop starts empty.",
         "DDL / IDENTITY / DEFAULT"},
        {"The sign that keeps count", "“The number of free spots was always wrong when somebody forgot to update the sign.”",
         "A STORED generated column is computed from other columns in its row. PostgreSQL updates it when those values change. "
         "For example, subtotal integer GENERATED ALWAYS AS (quantity * price) STORED records 12 for quantity 3 and price 4. "
         "Supply quantity and price in INSERT and leave subtotal out. A DEFAULT supplies an omitted value and does not recompute it on UPDATE.",
         "Create pens with id bigint GENERATED ALWAYS AS IDENTITY as primary key, required unique code text, and required integers capacity and occupied. Require positive capacity and occupancy from zero through capacity. Make vacancies a stored generated column equal to capacity minus occupied.",
         "Use GENERATED ALWAYS AS (capacity - occupied) STORED. A CHECK can refer to both columns. The id follows the previous room's pattern.", {},
         "The workshop starts empty."},
        {"A note with a sender", "“One note was in two drawers. Another was signed by a pen that doesn't exist.”",
         "ALTER TABLE changes a structure. A foreign key requires a match in another table. UNIQUE prevents duplicate values.",
         "In notes, make signature unique and have pen_code reference pens(code). Preserve both tables and their rows. Run /check.",
         "Use ALTER TABLE notes ADD UNIQUE (signature) and ADD FOREIGN KEY (pen_code) REFERENCES pens(code).",
         "Oito's note has a valid sender. Íris recognizes the wire number on the back."},
        {"Notes tied to the pen", "Íris says that when a pen is dismantled, the notes attached to it should go too.",
         "ON DELETE CASCADE propagates a referenced row's deletion. A composite UNIQUE applies to a combination of columns.",
         "In notes, make the pair signature, pen_code unique and reference pens(code) from pen_code with ON DELETE CASCADE. Preserve the records.",
         "Use two ADD clauses. Put ON DELETE CASCADE after REFERENCES."},
        {"Check the old cards later", "“We can enforce the new rule on incoming cards while we review the old ones.”",
         "NOT VALID adds the foreign key and already checks inserts and changes to the key. Existing rows can still contain invalid references. "
         "For example, an old card linked to a missing district can remain during installation. A new card with the same district is rejected. "
         "Fix the old reference before running ALTER TABLE cards VALIDATE CONSTRAINT key_name.",
         "Add a foreign key named notes_pen from notes(pen_code) to pens(code) with NOT VALID. Then validate it. Preserve the records.",
         "Use ADD CONSTRAINT ... FOREIGN KEY ... NOT VALID followed by VALIDATE CONSTRAINT."},
        {"The shift list", "“The spare battery arrived, the bell is ready, and that fake test is back on the list.”",
         "DML, the data manipulation language, changes the rows of a table that already exists. There are three commands, each with its own shape. "
         "INSERT INTO table (column1, column2) VALUES (value1, value2) adds a row. INTO names the table it goes into, the list in parentheses names the columns you will fill, and VALUES gives the values in the same order: the first value goes into the first column, and so on. A column left out of the list gets its DEFAULT or NULL. To insert several rows at once, separate the groups with commas: VALUES (...), (...). "
         "UPDATE table SET column = value WHERE condition changes rows that already exist. SET names the column that changes and its new value; to change more than one, separate them with commas: SET a = 1, b = 2. The value can use the column itself, as in SET charge = charge + 10. "
         "DELETE FROM table WHERE condition removes whole rows. FROM names the table they leave; there is no column list, because DELETE never removes just one field. "
         "In UPDATE and DELETE, WHERE picks the affected rows. Without WHERE, the command applies to the whole table. RETURNING shows the affected rows. "
         "Use INSERT INTO ... SELECT instead of VALUES to copy multiple rows from a query. To update from another table, use UPDATE ... FROM and match the keys in WHERE, with at most one source row for each row you update.",
         "In repairs, insert spare with status 'queued', change bell to 'ready', and remove simulation. Preserve lighthouse. Run /check.",
         "Use WHERE item = '...' in UPDATE and DELETE. The primary key is item.",
         "The spare battery powers the archive recorder. It holds a copy of the order that put the pasture to sleep."},
        {"Only copy readings that match", "The terminal gets readings out of order. Íris wants to apply only those that correspond to a known repair.",
         "UPDATE ... FROM takes new values from another table. A join condition identifies the rows to change.",
         "Copy status from readings to matching rows already in repairs by using UPDATE ... FROM. Keep every repair item.",
         "Match repairs.item to readings.item. spare is not in repairs yet.", {}, "repairs(item, status) and readings(item, status)"},
        {"Closing the inventory", "“The external list knows what arrived. Bring the inventory up to date and preserve the Lighthouse.”",
         "INSERT ... SELECT copies query results. NOT EXISTS helps identify keys that are missing from the destination.",
         "Update bell from the readings, insert items missing from repairs with INSERT ... SELECT, remove simulation and preserve lighthouse.",
         "Reuse the joined update, then insert SELECT results from readings filtered through NOT EXISTS.", {}, "repairs(item, status) and readings(item, status)"}
    }};
    return distrito;
}
