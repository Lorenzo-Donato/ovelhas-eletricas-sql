#include "campanha/ingles/textos.hpp"

const DistritoIngles& arquivoEmIngles() {
    static constexpr DistritoIngles distrito{{
        {"The new frequency", "“If the antenna is on the list, update its frequency. Otherwise, add it. The bell needs a channel too.”",
         "ON CONFLICT can turn an INSERT into an update when a unique key collides. EXCLUDED represents the proposed row.",
         "Use one INSERT ... ON CONFLICT DO UPDATE to register antenna at 92 and bell at 110 in channels. Preserve lighthouse. Run /check.",
         "Use name as the conflict key and a two-row VALUES list. Set frequency = EXCLUDED.frequency in DO UPDATE.",
         "The radio catches half a recording. Cobre leans closer, but the archive door does not recognize him."},
        {"Fine tuning", "“If the channel exists, the number is an adjustment. If it's new, that number is the whole frequency.”",
         "DO UPDATE can read the current row and the proposed row through EXCLUDED. Both values can enter the update expression.",
         "Use an upsert that adds 7 to antenna's current frequency and inserts bell at 110. Preserve lighthouse.",
         "Propose 7 for antenna and add channels.frequency to EXCLUDED.frequency in DO UPDATE."},
        {"No backwards tuning", "Cobre receives an old tape. The Lighthouse is listed at 90, but it already broadcasts at 100.",
         "A WHERE within DO UPDATE applies only to rows that conflicted. New rows still follow the INSERT path.",
         "In one upsert, propose antenna at 92, lighthouse at 90 and bell at 110. On conflict, update only when the proposed value is higher.",
         "After SET, compare EXCLUDED.frequency with channels.frequency in WHERE."},
        {"A key for reading", "“I want to read the incident book. The key they gave me can change the ink while the book stays closed.”",
         "DCL controls privileges with roles, GRANT and REVOKE. SELECT lets a role read, while UPDATE lets it change values.",
         "Grant the guard role SELECT on incidents. Revoke its existing UPDATE so it can read without having write privileges. Run /check.",
         "Use GRANT SELECT ON incidents TO guard and REVOKE UPDATE ON incidents FROM guard.",
         "Cobre reads the authorization aloud. Oito remembers choosing every word.",
         "incidents(id, message). The guard role can access the schema and starts with UPDATE on the table."},
        {"One column at a time", "Cobre only needs to count the IDs. The text stays with the sheep who wrote it.",
         "GRANT can name individual columns. For example, GRANT SELECT (title) ON bulletins TO reader gives access to title. "
         "If reader already has SELECT on the whole table, that grant still gives access to the other columns. "
         "has_column_privilege('reader', 'bulletins', 'draft', 'SELECT') also accounts for grants through other roles or PUBLIC.",
         "Let guard read incidents.id without access to message. Revoke its existing UPDATE.",
         "Use GRANT SELECT (id) ON incidents TO guard. Verify with /check.", {},
         "incidents(id, message). The guard role starts with UPDATE."},
        {"A window into the archive", "“I want the public board to show the numbers. We can keep the book inside.”",
         "A view stores a query definition. You can grant read access to the view while keeping the underlying table restricted.",
         "Create public_incidents as a view with a single id column from incidents. Give guard SELECT on the view and no read or write privilege on the base table.",
         "CREATE VIEW, GRANT on the view, and REVOKE the initial UPDATE on the base table.", {},
         "incidents(id, message). The guard role starts with UPDATE."},
        {"Two tests for one bell", "“The last test burned a coil. Try 99 on the simulator, roll it back, then record the real charges together.”",
         "Outside BEGIN, each successful statement commits automatically. Inside the block, COMMIT confirms every change together and ROLLBACK discards them. A SQL error can abort the block; use ROLLBACK before starting another. The board distinguishes pending charges from committed ones.",
         "In panel, test 99 on bell within a transaction and undo it with ROLLBACK. In another transaction, set bell to 35 and bridge to 45 and COMMIT. Run /check.",
         "Explicitly open and close both transactions. To run the whole script, open /editor, paste the SQL, and type /run at draft>. Then use /check.",
         "The bell rings so softly that sleeping sheep only twitch their ears.",
         "panel(circuit, charge). The bell starts at 10 and the bridge starts at 20."},
        {"Two circuits, one trial", "Cobre simulates a spike in both circuits. The real operation only needs a bridge adjustment.",
         "ROLLBACK undoes a whole transaction, including updates to several different rows. You can start another transaction afterward.",
         "In one transaction, test 99 on bell and then bridge and roll back. In another, set bridge to 55 and commit. bell must end at 10.",
         "Use two UPDATEs before the first ROLLBACK and one in the second transaction.", {},
         "panel(circuit, charge). The bell starts at 10 and the bridge starts at 20."},
        {"An isolated vigil", "“The final decision needs a consistent view of the panel. Throw out the test and open the circuit again.”",
         "SET TRANSACTION ISOLATION LEVEL configures the current transaction. Set it before reading or writing the panel. SERIALIZABLE is the strongest isolation level.",
         "Test 99 on bell and roll it back. Start another transaction, set it to SERIALIZABLE via SET TRANSACTION, set bell to 37 and bridge to 42, then commit.",
         "After the second BEGIN, use SET TRANSACTION ISOLATION LEVEL SERIALIZABLE before the first UPDATE.", {},
         "panel(circuit, charge). The bell starts at 10 and the bridge starts at 20."}
    }};
    return distrito;
}
