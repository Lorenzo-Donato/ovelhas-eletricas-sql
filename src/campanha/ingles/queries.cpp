#include "campanha/ingles/textos.hpp"

const QueriesIngles& queriesEmIngles() {
    static constexpr QueriesIngles missoes{{
        {"Who can read what?", "“Messages came in from across the pasture. Sealed notes belong on their writers' boards only.”",
         "A feed has two separate jobs: choose which rows a reader can see, and attach optional information. An inner join to the verifier would hide messages that still have no seal.",
         "For the reader in shift, show message id, title, author's name and verifier's name. Include public messages and the reader's own private ones. Use NULL when there is no verifier. Sort by issued_at DESC, id DESC.",
         "Join sheep twice with different aliases. Use LEFT JOIN for the verifier, and OR between the two access rules.", {}, {}, "Feed / visibility / LEFT JOIN"},
        {"The page after the signal", "Cobre splices two tapes together. “One carries messages and the other records shared collections. I need to resume exactly where I left off.”",
         "UNION ALL requires matching column shapes. A pagination cursor uses every sorting key. "
         "Run SELECT (8,2) < (8,3), (7,99) < (8,3); to see both comparisons return true. The first differing position decides the order. "
         "When every key is sorted DESC, the next page uses tuples smaller than the last tuple on the previous page.",
         "Merge messages visible to the reader (public or her own) with shares of published collections where shared_at exists. Show timestamp, kind ('post' or 'collection'), event id (posts.id or interactions.id) and title. Return up to five rows strictly before the shift cursor, ordered by timestamp, kind and id, all DESC.",
         "Align the four fields in a CTE. Use (instant, kind, id) < (p.cursor_at, p.cursor_kind, p.cursor_id).", {}, {}, "UNION ALL / keyset pagination / row comparison"},
        {"One board for every reaction", "“One box received nine calls. I still want the empty box on the board.”",
         "Aggregate events before joining to the catalog. FILTER chooses which rows feed one aggregate. "
         "Run SELECT COUNT(*) FILTER (WHERE n > 0), COUNT(*) FROM (VALUES (-1),(2),(NULL)) AS v(n); to get 1 and 3. "
         "COALESCE supplies zeros for collections without events. A NULL vote is excluded from positive and negative counts.",
         "For each published collection, show its id, saved count, positive votes and negative votes, in that order. Include collections without interactions with zeros. Sort by id ascending.",
         "Compute COUNT(*) FILTER (WHERE vote IS FALSE) for negatives, then LEFT JOIN the metrics to the collection list.", {}, {}, "Batch aggregation / FILTER / COALESCE"},
        {"Who shares my frequency?", "“I’m looking for someone who knows bridges and batteries, even if they wrote about one and collected notes on the other.”",
         "EXISTS answers whether a match is present without multiplying rows for repeat messages. Make one candidate/topic pair and count the topics that match.",
         "Recommend sheep other than the reader and staff. An interests topic counts if the candidate authored a public message on it or published a collection containing a public message on it. Show id, name and distinct matching topic count. Sort by seal DESC, count DESC, id ASC.",
         "CROSS JOIN interests and combine two correlated EXISTS conditions, one for authorship and one for collecting.", {}, {}, "Correlated EXISTS / sets / ranking"},
        {"Friends of the Lighthouse's friends", "“Friendships were recorded in the order someone asked. For new suggestions, we need to be able to walk either way.”",
         "Normalize every accepted friendship to two edges. Take two hops and count distinct intermediaries. Exclude every direct link, including pending and declined ones.",
         "Suggest second-degree contacts through accepted friendships. Exclude the reader, staff, and anyone with a direct link to the reader in either direction and any state. Show id, name and number of mutual friends. Sort by count DESC and id ASC.",
         "Use UNION ALL to make both directions, join the edges twice, and use NOT EXISTS against bonds without filtering its state.", {}, {}, "Undirected graph / COUNT DISTINCT / anti-join"},
        {"Which review counts now?", "“The same card has two marks. The newer review wins even when the recorded times tie.”",
         "Rank reviews per card in the target collection. Only the most recent review should set its next date. LEFT JOIN retains cards with no history.",
         "In the reader's focus_collection, show id, title and next_at for public cards available now. Ignore reviews after as_of. Pick the latest by happened_at and then highest id. Include cards without a review or next date. Order by next_at ASC NULLS LAST and id ASC.",
         "Use ROW_NUMBER partitioned by card and ordered by occurred time and id descending. Put rn = 1 in the LEFT JOIN.", {}, {}, "Latest row per card / window functions / NULLS LAST"},
        {"How much fits in today's shift?", "Íris makes two tally marks for the same card and erases one. “Two passes on one subject count once against the quota.”",
         "Daily counts need a time range and the right deduplication key. Aggregate usage by collection, then use GREATEST to prevent a negative balance.",
         "For each published collection, show id, quota, number of distinct public cards the reader reviewed from midnight through now inclusive, and quota remaining with a floor of zero. Count only cards belonging to that collection. Include zero usage and order by id.",
         "Join items on both keys, use COUNT(DISTINCT v.post_id), and COALESCE missing counts before subtracting.", {}, {}, "Daily quota / COUNT DISTINCT / GREATEST"},
        {"The Lighthouse in one query", "“Three reports for the same collection gave me three different totals. Give me one line per collection that I can read over the radio.”",
         "Start with published collections. Test each count on its own. Joining two cards to three interactions before grouping produces six rows.\n\n"
         "DISTINCT ON (group_key) keeps each group's first row according to ORDER BY. Start the sort with the group key, then pick the row. For example, SELECT DISTINCT ON (g) g, n FROM (VALUES ('A', 1), ('A', 3), ('B', 2)) AS v(g,n) ORDER BY g, n DESC; returns A/3 and B/2.\n\n"
         "A LATERAL subquery can read columns from the current row on its left. Run SELECT a.n, b.following FROM (VALUES (1), (2)) AS a(n) LEFT JOIN LATERAL (SELECT a.n + 1 AS following WHERE a.n = 1) b ON true; The n = 2 row stays with following NULL.",
         "For every published collection, show id, public card count, number of sheep who saved it and the reader's next card title. Use the latest review up through as_of for each collection/card pair (happened_at DESC, id DESC). Among public cards due now or without a next date, choose by next_at ASC NULLS LAST then id ASC. Use NULL when none is available. Order by collection id.",
         "Separate both counts into CTEs. Use DISTINCT ON for the latest review, then LEFT JOIN LATERAL with ORDER BY and LIMIT 1 for the next card.", {}, {}, "Pre-aggregation / DISTINCT ON / LEFT JOIN LATERAL"}
    }};
    return missoes;
}
