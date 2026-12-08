#include "campanha/ingles/textos.hpp"

const DistritoIngles& pastoEmIngles() {
    static constexpr DistritoIngles distrito{{
        {"The five o'clock census", "Oito nudges you with her nose. “Everyone fell asleep together. Read their tags before they go dark.”",
         "A table organizes data into rows and columns. Each row in sheep describes one sheep. SELECT chooses the columns. FROM names the table.",
         "Show every sheep's name and charge, in that column order. The row order is up to you.",
         "Put a comma between name and charge. A semicolon can end the statement.",
         "Oito counts six tags. “We're all still here.” The first lamp comes on."},
        {"Who answers from each sector", "Oito turns on the radio. “I don't need every sheep. I just want to know which sectors have a voice.”",
         "DISTINCT right after SELECT drops repeated rows from the result. Each combination of the chosen columns appears only once. NULL counts as a value too: several rows with no sector become a single row with NULL.\n\n"
         "Try this query.\nSELECT DISTINCT x FROM (VALUES (1), (1), (NULL), (NULL)) AS t(x);\n"
         "The result has two rows: 1 and NULL.",
         "Show each sector_id in the flock exactly once, including the missing sector. Row order is up to you.",
         "Put DISTINCT right after SELECT and choose only the sector_id column.", {}, {}, {},
         "SELECT DISTINCT x FROM (VALUES (1), (1), (NULL), (NULL)) AS t(x);\nFour input rows, two output rows: 1 and NULL.",
         "SELECT sector_id alone would return one row per sheep, with repeated sectors. DISTINCT merges identical rows, including those with a NULL sector, leaving one row for each sector with a voice on the radio."},
        {"Two lines for the first train", "“Duna wants labels on the tags. Every charge of 80 or more goes in the priority line.”",
         "CASE produces a value for each row. WHEN tests the condition, THEN gives the value when it is true, ELSE handles the rest, and END closes the expression. WHERE removes rows. CASE in SELECT keeps the rows and gives each one a value.\n\n"
         "Run SELECT CASE WHEN 9 >= 10 THEN 'high' ELSE 'low' END AS band; The result is 'low'.",
         "Show name, charge and a label of 'priority' for charge of at least 80, or 'routine' otherwise.",
         "Add CASE WHEN charge >= 80 THEN ... ELSE ... END after the first two columns."},
        {"Enough charge to cross", "“The bridge can manage two trips. Send the fullest batteries first.”",
         "WHERE keeps rows that match a condition (such as charge >= 80). ORDER BY controls output order; DESC sorts largest first, ASC is the default, and a comma separates tie-breaking keys. LIMIT caps the output after sorting.",
         "Show name and charge for the two most charged sheep among those with at least 80. Sort charge descending and break ties by name ascending.",
         "Filter with charge >= 80. Separate ordering keys with a comma. ASC is the default.",
         "Duna crosses. A second pair of footprints appears in the soot."},
        {"The middle train", "“Only line T1 leaves today. Nearly flat batteries stay at the station, and overfull ones ride in the freight car.”",
         "A view is a saved query with a name: read it with SELECT and put its name in FROM, just like a table. Use /data train_tickets to inspect it.\n\n"
         "LIKE matches text against a pattern: % accepts any sequence of characters and _ accepts exactly one. BETWEEN includes both endpoints, and AND requires both conditions to be true.\n\n"
         "Try this query.\nSELECT 'T1-4' LIKE 'T1-%', 'T2-5' LIKE 'T1-%', 40 BETWEEN 40 AND 94;\n"
         "The result is true, false and true.",
         "Show name and charge for everyone with a line T1 ticket (it starts with 'T1-') and a charge of 40 through 94 inclusive. Sort charge descending and break ties by name ascending.",
         "Combine ticket LIKE 'T1-%' with charge BETWEEN 40 AND 94, then order by charge DESC, name.", {}, {}, {},
         "SELECT 'T1-4' LIKE 'T1-%', 'T2-5' LIKE 'T1-%', 40 BETWEEN 40 AND 94;\nReturns true, false and true: % accepts the rest of the ticket, and BETWEEN includes the endpoint.",
         "FROM reads the ticket view. WHERE keeps only tickets starting with 'T1-' and charges from 40 to 94. ORDER BY charge DESC, name lists the fullest batteries first and breaks ties by name."},
        {"Room for one more", "“If two batteries tie for the last seat, both can cross. The bridge can handle it.”",
         "FETCH FIRST 1 ROW WITH TIES keeps every row tied for first according to the ORDER BY in that query. With charges of 9, 9 and 7, sorting only by charge descending keeps both 9s. Adding the name to the inner ORDER BY breaks that tie if the names differ.\n\n"
         "A subquery in FROM (a derived table) goes in parentheses and requires an alias, as in FROM (SELECT ...) AS vacancies. The outer query sorts the selected rows without changing which rows passed the cutoff.\n\n"
         "Try this standalone query:\n"
         "SELECT name, charge FROM (\n"
         "  SELECT name, charge FROM (VALUES ('Lume', 9), ('Duna', 9), ('Nuvem', 7)) AS t(name, charge)\n"
         "  ORDER BY charge DESC FETCH FIRST 1 ROW WITH TIES\n"
         ") AS vacancies ORDER BY charge DESC, name;\n"
         "The inner query selects both tied 9s (Lume and Duna) and the outer query sorts them by name (Duna, Lume).",
         "Show name and charge for the top two positions by charge, including all ties for second place. Sort output by charge descending, then name ascending.",
         "Use a subquery ordered by charge only with FETCH FIRST 2 ROWS WITH TIES. Break ties by name in the outer query.", {}, {}, {},
         "SELECT name, charge FROM (\n"
         "  SELECT name, charge FROM (VALUES ('Lume', 9), ('Duna', 9), ('Nuvem', 7)) AS t(name, charge)\n"
         "  ORDER BY charge DESC FETCH FIRST 1 ROW WITH TIES\n"
         ") AS vacancies ORDER BY charge DESC, name;\n"
         "Returns Duna (9) and Lume (9): the derived table keeps the tie on charge and the outer query breaks ties by name.",
         "The inner derived table sorts only by charge DESC with FETCH FIRST 2 ROWS WITH TIES so all ties for second place survive. "
         "The outer query reads that named result (vacancies) and sorts by charge DESC, name without changing who made the cut."},
        {"The unnamed dream", "“My tag has no dream written on it,” Nuvem says. “Does that mean I stopped dreaming?”",
         "NULL represents an absent or unknown value. Use IS NULL in the filter: dream = NULL evaluates to unknown and does not pass WHERE. COALESCE(dream, 'no record') replaces NULL with a label in the output without changing the stored row.",
         "Show name and the text 'no record' for sheep whose dream is NULL. Use IS NULL to filter and COALESCE for the label.",
         "Use COALESCE(dream, 'no record') as the second expression, and test dream IS NULL in WHERE.",
         "Nuvem turns her tag faceup. “Then I can still tell you what I saw.”"},
        {"The review that never was", "Oito opens the review calendar. “Each one comes back a week later. And the ones that were never scheduled?”",
         "review_schedule is a view: read it with SELECT and put its name in FROM. Use /data review_schedule to inspect it.\n\n"
         "Adding a whole number to a DATE moves it forward that many days. But any arithmetic with NULL yields NULL, and review_date = NULL is never true, not even for rows without a date. To ask about absence, use IS NULL, which always returns true or false.\n\n"
         "Try this query.\nSELECT DATE '2142-05-18' + 7, CAST(NULL AS date) + 7, NULL = NULL, NULL IS NULL;\n"
         "The result is 2142-05-25, NULL, NULL and true.",
         "From the schedule, show name, the next review date (seven days after review_date) and, last, a Boolean telling whether the review was never scheduled. Include every row.",
         "Use review_date + 7 and review_date IS NULL as the second and third expressions in SELECT.", {}, {}, {},
         "SELECT DATE '2142-05-18' + 7, CAST(NULL AS date) + 7, NULL = NULL, NULL IS NULL;\nReturns 2142-05-25, NULL, NULL and true: only IS NULL answers about absence.",
         "review_date + 7 moves the date one week ahead, and rows without a date stay without one. review_date IS NULL becomes a Boolean column marking who was never scheduled; = NULL would give NULL on every row."},
        {"The space a dream takes", "“There were three spaces on the tape. I thought it meant something,” Nuvem says.",
         "Read the expression from the inside out. BTRIM trims spaces, so '   ' becomes ''. The empty string is a value. NULLIF('', '') returns NULL, which represents absence. COALESCE replaces that absence with your chosen text.\n\n"
         "Run SELECT COALESCE(NULLIF(BTRIM('   '), ''), 'no reading'); and compare it with the same expression for '  rain  '. The results are 'no reading' and 'rain'.",
         "Show every sheep's name and normalized dream. Display 'no record' for NULL, an empty string or a string made only of spaces.",
         "Trim first, compare against the empty string with NULLIF, then apply COALESCE.", {},
         "sheep(id, name, sector_id, charge, dream, awake). Dreams can be NULL, empty, or filled in."}
    }};
    return distrito;
}
