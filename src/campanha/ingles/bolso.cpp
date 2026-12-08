#include "campanha/ingles/textos.hpp"

const BolsoIngles& bolsoEmIngles() {
    static constexpr BolsoIngles missoes{{
        {"The tag beneath the soot", "Íris blows dust off a cable. “Two letters and three digits. Anything else is probably soot in the scanner.”",
         "Trim and normalize the text before testing it. The ^ and $ anchors delimit the whole string. Quantifiers control repetition: + requires one or more, {n} requires exactly n occurrences (e.g. [A-Z]{2} matches two letters), and ? makes the preceding item optional (0 or 1 occurrence). Parentheses capture parts that regexp_matches returns as an array. Without a match the function returns zero rows, so CROSS JOIN LATERAL drops that input.\n\n"
         "Run SELECT parts[1], parts[2]::integer FROM regexp_matches('T-07', '^([A-Z])-([0-9]+)$') AS m(parts); to get T and 7. Array positions start at 1.",
         "Show id, uppercase prefix and integer number for valid tags. Trim spaces and normalize case before accepting exactly two A–Z letters, a hyphen and three digits. Exclude NULL and invalid tags. Sort by id.",
         "CROSS JOIN LATERAL to regexp_matches on UPPER(BTRIM(...)). The first capture is the prefix and the second is the number.",
         {}, "readings(id, raw_reading). A valid example is 'rx-007'."},
        {"A battery that needs its fractions", "Duna marks nine units across two ticks of the ruler. “If you say four, someone will be in the dark for half an hour.”",
         "In PostgreSQL, dividing one integer by another truncates the fractional part. Cast an operand to numeric before dividing. NULLIF can turn a zero denominator into NULL.",
         "Show id and charge per hour, rounded to two decimal places. Keep rows with zero hours and return NULL for their rate. Sort by id.",
         "Use ROUND(charge::numeric / NULLIF(hours, 0), 2). Cast before dividing."},
        {"The hour nobody heard", "Cobre leaves three gaps on the tape. “If an hour had no signal, I need to see a zero.”",
         "DATE_TRUNC finds the top of the hour. GENERATE_SERIES(start, stop, step) returns the marks reached by repeated steps. Run SELECT * FROM GENERATE_SERIES(2, 6, 2); to get 2, 4 and 6. With timestamps the step can be INTERVAL '1 hour'.\n\n"
         "Put the marks on the preserved side of a LEFT JOIN. A reading belongs to the bucket that starts at or before the reading and ends after it. Count the reading id to get zero for a bucket with no match.",
         "Show hour start and reading count for the three completed hours before shift.as_of. Exclude the current hour, include empty hours, and sort oldest first.",
         "Truncate as_of to the hour. Generate three buckets, then LEFT JOIN on issued_at >= bucket AND issued_at < bucket + INTERVAL '1 hour'. Count the reading id."},
        {"Two receivers, one call", "Nuvem hangs two slips on the same nail. “Show me the reports that reached both radios and are still open.”",
         "Set operators compare whole rows from compatible results. INTERSECT keeps rows present in both. EXCEPT removes rows found in the second result.",
         "Show one column of codes heard by reports_a and reports_b, excluding closed_reports. Return each code once and sort by code.",
         "Calculate the intersection in a CTE, then use EXCEPT against the closed list.",
         {}, "reports_a(code), reports_b(code), closed_reports(code). Codes can repeat."},
        {"The subtotal that looked like a sector", "Íris points to two blanks. “One means we don't know the origin. The other means we added things up. Can you tell them apart?”",
         "GROUPING SETS asks for several aggregation levels. GROUPING identifies dimensions omitted by a grouping set, even when the source data already contains NULL. "
         "Example: SELECT k, SUM(n), GROUPING(k) FROM (VALUES ('A',2),(NULL,4)) AS v(k,n) GROUP BY GROUPING SETS ((k),()) ORDER BY GROUPING(k), k;\n"
         "The source NULL sums to 4 and has mask 0. The total NULL sums to 6 and has mask 1.",
         "Show sector, origin, total charge and GROUPING(sector, origin). Include detail by sector and origin, sector subtotals and a grand total. Sort by GROUPING(sector), sector NULLS LAST, GROUPING(origin), origin NULLS LAST.",
         "Use GROUP BY GROUPING SETS ((sector, origin), (sector), ()). The mask is 0 for detail, 1 for a subtotal and 3 for the grand total.",
         {}, "reports(sector, origin, charge). A NULL origin can be a real data value."},
        {"The pulse before this one", "“That spike could belong to a single sheep. Give me the change since the previous reading and the average of the last three.”",
         "LAG reads the previous row in its window. It returns NULL for the first row. A ROWS frame counts rows in the specified order. "
         "Example: SELECT n, LAG(n) OVER (ORDER BY n), SUM(n) OVER (ORDER BY n ROWS BETWEEN 1 PRECEDING AND CURRENT ROW) "
         "FROM (VALUES (2),(4),(8)) AS v(n) ORDER BY n;\nThe sums are 2, 6, and 12 because the frame uses the current row and up to one preceding row.",
         "Show id, the change from the previous charge, and the moving average of up to three readings rounded to two decimals. Calculate by sector, ordering by tick and then id ascending. The first change is NULL. Sort by sector, tick and id.",
         "Use LAG(charge) with PARTITION BY sector and ORDER BY tick, id. Add ROWS BETWEEN 2 PRECEDING AND CURRENT ROW to the AVG window.",
         {}, "pulses(id, sector, tick, charge). Several readings can share the same tick.", "LAG / AVG / ROWS frame"},
        {"Who printed the second plate?", "Three plates fall onto the counter. “Before deleting anything, I want to see even the first one that came in.”",
         "Grouping by the normalized key reveals duplicates. Join those groups back to the source rows to recover every plate in each group.",
         "Show id, channel, code normalized with LOWER and BTRIM, and group count. Include every plate whose normalized code repeats on the same channel. Ignore codes that are empty after trimming. Sort by channel, normalized code and id.",
         "Normalize in a CTE. Use GROUP BY channel, code HAVING COUNT(*) > 1 in a second CTE, then join back on both keys.",
         {}, "plates(id, channel, code). The same code on different channels belongs to separate groups."}
    }};
    return missoes;
}
