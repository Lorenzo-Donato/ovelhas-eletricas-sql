#include "campanha/ingles/textos.hpp"

const DistritoIngles& estacaoEmIngles() {
    static constexpr DistritoIngles distrito{{
        {"Two signs for every place", "“Tags have numbers and platform signs have names. How do I tell who took the Antenna line?”",
         "JOIN combines rows using the condition in ON. With sheep AS sh and sectors AS sec, sh.name is the sheep's name and sec.name is the sector's name. Several sheep can repeat the sector name. SELECT DISTINCT sec.name removes duplicate output rows when you want a sector list.",
         "Show the sheep name and sector name for each sheep with a registered sector. Use JOIN to connect the tables.",
         "Use sheep AS sh and sectors AS sec. Match sh.sector_id = sec.id and select sh.name and sec.name. Other aliases work if you use them consistently.",
         "The signs blink in sync again. Faísca notices that Duna has vanished from the board.", {}, "INNER JOIN / keys"},
        {"Time to come back", "Spark checks the patrol clock. “Call everyone who's due back, including anyone due right now.”",
         "The patrol_deadlines view records each sheep ID and when that sheep is due back. The first join finds the sector for each registered sheep. The second adds its deadline. A sheep without a sector is dropped by the first join.\n\n"
         "NOW() returns the instant the transaction began, as a TIMESTAMPTZ. Every call in that transaction returns the same instant. Use <= for sheep due right now. With a NULL deadline the comparison is unknown, and WHERE keeps only true results.",
         "Show sector, sheep name and charge for awake sheep with a registered sector whose return deadline has passed or is due right now. Use NOW() and skip sheep without a deadline.",
         "Join patrol_deadlines on the sheep ID and filter on p.due_at <= NOW(). A NULL deadline does not pass that filter."},
        {"Company for the crossing", "Every sheep crossing the gallery needs a companion from the same sector.",
         "A self join reads the same table with two aliases. For a sector with IDs 4 and 9, matching only the sector allows (4,4), (4,9), (9,4) and (9,9). With a.id < b.id only (4,9) remains. This removes both self-pairs and reversed pairs.",
         "Show sector and both names for each pair in the same sector, with the lower-ID sheep first. Exclude sheep without a sector.",
         "Give sheep two aliases, a and b. Match their sector_id and require a.id < b.id. Join sectors AS sec for sec.name."},
        {"The sheep outside the route", "Duna steps out from behind a pillar. “Can you keep me on the list while my sector is blank?”",
         "LEFT JOIN preserves every row from the left table. To find rows without a match, test the right-hand key with IS NULL. NOT EXISTS with the same match condition also finds missing rows. IN (SELECT ...) tests membership; NOT IN can unexpectedly discard rows if the list contains NULL.",
         "Show every sheep's name and its sector. Display 'no sector' where there is no match. Use LEFT JOIN.",
         "Start with sheep AS sh and LEFT JOIN sectors AS sec. Apply COALESCE to sec.name.",
         "Duna's lamp blinks at the edge of the board. She decides to help with the count."},
        {"Where nobody answers", "“A sector can be full and still have nobody awake to answer the radio.”",
         "Put the awake test in ON to decide which pairs count. A sector with only sleeping sheep gets one unmatched row, just like an empty sector. Use WHERE to test the sheep's key with IS NULL. A column that can already be NULL would confuse a real row with an unmatched row.",
         "List the names of sectors without any awake sheep. Include empty sectors.",
         "Use sh for sheep. Put sh.awake inside ON, then use sh.id IS NULL in WHERE."},
        {}, // Aurora: caso do blecaute em investigacoes.cpp
        {"Where the bell echoes", "“Two voices can carry the bell across the bridge. Which sectors have enough company?”",
         "GROUP BY combines rows by key. COUNT(*) counts all rows; COUNT(DISTINCT sh.id) counts each sheep once. WHERE filters rows before grouping; HAVING filters groups by aggregate results. A scalar subquery such as (SELECT AVG(charge) FROM sheep) supplies one value for comparisons.",
         "Show name and sheep count for sectors with at least two sheep. Use GROUP BY and HAVING. Leave out sheep without a sector.",
         "Join sectors AS sec to sheep AS sh. Group by sec.id and sec.name and use HAVING COUNT(*) >= 2.",
         "Faísca records each echo. Played together, the recordings reveal a click from the workshop."},
        {"The weight of silence", "“Counting voices is a start. Now tell me how much charge each group can share.”",
         "SUM adds the charge for the group. AVG yields the mean. Use HAVING to filter by the group's total and ROUND(value, 2) to round the mean in the output. For example, SELECT ROUND(7::numeric / 3, 2); yields 2.33.",
         "For sectors with total charge above 100, show sector, total charge and average charge rounded to two decimals. Ignore sheep without a sector.",
         "Use sh for sheep. Use SUM(sh.charge) in SELECT and HAVING, and ROUND(AVG(sh.charge), 2) for the average."},
        {}  // Aurora: caso do blecaute em investigacoes.cpp
    }};
    return distrito;
}
