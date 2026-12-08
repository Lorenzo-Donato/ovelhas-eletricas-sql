#include "campanha/ingles/textos.hpp"

const DistritoIngles& pastoEmIngles() {
    static constexpr DistritoIngles distrito{{
        {"The five o'clock census", "Oito nudges you with her nose. “Everyone fell asleep together. Read their tags before they go dark.”",
         "A table organizes data into rows and columns. Each row in sheep describes one sheep. SELECT chooses the columns. FROM names the table.",
         "Show every sheep's name and charge, in that column order. The row order is up to you.",
         "Put a comma between name and charge. A semicolon can end the statement.",
         "Oito counts six tags. “We're all still here.” The first lamp comes on."},
        {"The next review", "Oito opens the review calendar. “Each one comes back a week later. I want the next date right next to the borrowed battery.”",
         "A view is a saved query with a name. Read its columns with SELECT and put the view's name in FROM, just like a table. "
         "Here, review_schedule provides name, charge and review_date. Use /data review_schedule to inspect it.\n\n"
         "SELECT calculates expressions for the output and leaves stored data intact. AS names a calculated column. DATE is a calendar day. Adding a whole number to a DATE advances it that many days. A NULL date stays NULL.\n\n"
         "Try this query.\nSELECT 20 + 2 AS test, DATE '2142-05-18' + 3 AS follow_up;\n"
         "The result has test = 22 and follow_up = 2142-05-21.",
         "Query the review_schedule view. For every row, show name, charge plus 5, and the date seven days after review_date, in that order.",
         "Start with the view's name in FROM. In SELECT, keep name and add the requested numbers to charge and review_date. You can name the results with AS.", {}, {}, {},
         "SELECT 20 + 2 AS test, DATE '2142-05-18' + 3 AS follow_up;\nOne expression returns 22. The other returns 2142-05-21.",
         "FROM selects the view with the review date. SELECT returns name, adds 5 to charge, then adds seven days to the date. AS names the two calculated columns. The result keeps one row for each record in the schedule."},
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
        {"The middle train", "“Flat batteries stay at the station. Full ones already have a seat. I need three from the middle.”",
         "awake is a Boolean column. WHERE awake keeps rows where it is TRUE. FALSE and NULL are left out. BETWEEN includes both endpoints, and AND requires both conditions to be true.\n\n"
         "Run SELECT true AND 10 BETWEEN 10 AND 20, false AND 10 BETWEEN 10 AND 20; The first output is true and the second is false.",
         "Among awake sheep with a charge of 40 through 94 inclusive, show name and charge for up to three. Sort charge ascending and break ties by name ascending.",
         "Combine awake with charge BETWEEN 40 AND 94, then order by charge, name."},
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
        {"A label for what is missing", "Nuvem wants a row for every tag, even where the memory is missing.",
         "A condition can be a result column. IS NULL yields a Boolean for each row.",
         "Show name, dream or 'no record', and a Boolean indicating whether the original dream was NULL.",
         "Put COALESCE(dream, 'no record') and dream IS NULL in separate columns."},
        {"The space a dream takes", "“There were three spaces on the tape. I thought it meant something,” Nuvem says.",
         "Read the expression from the inside out. BTRIM trims spaces, so '   ' becomes ''. The empty string is a value. NULLIF('', '') returns NULL, which represents absence. COALESCE replaces that absence with your chosen text.\n\n"
         "Run SELECT COALESCE(NULLIF(BTRIM('   '), ''), 'no reading'); and compare it with the same expression for '  rain  '. The results are 'no reading' and 'rain'.",
         "Show every sheep's name and normalized dream. Display 'no record' for NULL, an empty string or a string made only of spaces.",
         "Trim first, compare against the empty string with NULLIF, then apply COALESCE.", {},
         "sheep(id, name, sector_id, charge, dream, awake). Dreams can be NULL, empty, or filled in."}
    }};
    return distrito;
}
