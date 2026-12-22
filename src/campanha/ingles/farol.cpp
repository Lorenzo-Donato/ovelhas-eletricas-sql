#include "campanha/ingles/textos.hpp"

const DistritoIngles& farolEmIngles() {
    static constexpr DistritoIngles distrito{{
        {"A pulse without delay", "“There are thousands of pulses in the lens. I need the five latest from sector 7 while the transmitter is open.”",
         "A B-tree can speed equality and range searches and provide an order. A composite index has ordered keys. EXPLAIN shows the plan PostgreSQL chooses.",
         "Create a two-key B-tree on pulses (sector, tick), in that order. EXPLAIN SELECT id, tick FROM pulses WHERE sector = 7 ORDER BY tick DESC LIMIT 5. Inspect the plan and run /check.",
         "Use /plan to compare. CREATE INDEX ... ON pulses (sector, tick) defaults to B-tree. A scan can run backwards.",
         "The beam finds the pulses in time. One of the requests bears Duna's signature.",
         "pulses(id, sector, tick, origin, state). There are 24,000 pulses; tick is their position in time.", "Composite B-tree index / EXPLAIN"},
        {"Two directions, one tree", "“I want the sectors in ascending order, but the newest pulse first within each sector.”",
         "Scanning a B-tree backwards reverses every key. Mixed sort directions may need to be defined in the index itself.",
         "Create a B-tree on pulses (sector ASC, tick DESC). Compare the EXPLAIN plan for the first ten pulses ordered by sector ASC, tick DESC and run /check.",
         "Specify ASC and DESC in CREATE INDEX. /plan shows the original and current plans.", {},
         "pulses(id, sector, tick, origin, state). There are 24,000 pulses."},
        {"One trip fewer", "Íris wonders if the index can supply the data without looking up every row in the table.",
         "INCLUDE stores extra columns as payload rather than sorting keys. An index-only scan can still visit the table to check row visibility.",
         "Create a B-tree on (sector, tick) with INCLUDE (id). Compare EXPLAIN for the five most recent pulses in sector 7 and run /check.",
         "Put INCLUDE (id) after the two keys. Use /plan to view the scan type.", {},
         "pulses(id, sector, tick, origin, state). There are 24,000 pulses."},
        {"Only pending requests", "“The names came from different radios. 'Antenna' and 'antenna' are the same place. I only need pending requests.”",
         "An expression index stores a computed key. A partial index only covers rows that pass its predicate. The query must imply that predicate for the planner to consider the index.",
         "Index lower(origin) in pulses only where state = 'pending'. EXPLAIN the search for lower(origin) = 'antenna' and state = 'pending', then run /check.",
         "Put the expression inside the index parentheses and the predicate in WHERE afterward. /plan shows the reference plan.",
         "The Lighthouse separates the open requests. Some ask to wake up. Others ask for five more minutes.",
         "pulses(id, sector, tick, origin, state). Most pulses were already read; only a small fraction are pending.",
         "Partial and expression indexes / EXPLAIN"},
        {"The answered frequency", "“Tune the radio to read signals and look them up in uppercase.”",
         "The expression and the predicate in the index must fit the query the planner needs to run.",
         "Index upper(origin) where state = 'read'. EXPLAIN the search for upper(origin) = 'ANTENNA' in the same state, then run /check.",
         "Use upper in both places and the predicate for read pulses.", {},
         "pulses(id, sector, tick, origin, state). Most pulses have already been read."},
        {"The sector seven slot", "“Sector seven only needs the newest pending pulses from each origin.”",
         "A partial index can have multiple keys and a combined predicate. An equality match on the first key lets the second support ordering.",
         "Create a B-tree on (lower(origin), tick) restricted to state = 'pending' and sector = 7. Compare EXPLAIN for up to five recent pulses from antenna in that subset.",
         "Repeat both conditions in the lookup and order by tick descending.", {},
         "pulses(id, sector, tick, origin, state). Only a small fraction of pulses are pending."},
        {"What the Lighthouse dreams", "Oito stretches out on the warm cable. “The signal repeats. Follow the cables to learn who's still listening.”",
         "A recursive CTE begins with an anchor. Each step reads the rows from the previous round. Run this four-row sequence.\n"
         "WITH RECURSIVE steps(n) AS (VALUES (1) UNION ALL SELECT n + 1 FROM steps WHERE n < 4) SELECT n FROM steps ORDER BY n;\n"
         "VALUES starts at 1. The step produces 2, 3 and 4 in successive rounds. The condition n < 4 leaves the final round empty.\n\n"
         "In A → B → C → A, each step follows an edge from the previous point. Use UNION to discard already seen rows. If rows also hold depth, (A, 0) and (A, 3) differ and the cycle needs another check.",
         "Starting at 'lighthouse', follow directed edges origin → destination. Use WITH RECURSIVE to list each reachable node once in one column, including lighthouse. Exclude disconnected and incoming-only nodes.",
         "Anchor with VALUES ('lighthouse'::text). Join the recursive point to the next edge's origin and return its destination. Use UNION without ALL.",
         "The radio clicks. Different voices come from the reachable points. Oito turns the bell down to the volume of a conversation.",
         "links(origin, destination). The graph has directed edges, cycles, and multiple paths to a node.", "WITH RECURSIVE / UNION / cycles",
         "In Pulse you walked exactly two hops over links with a self-join. In a recursive CTE, the anchor starts at 'lighthouse', the recursive step repeats that same JOIN from already reached nodes, and UNION deduplicates nodes so cycles terminate cleanly.",
         "WITH RECURSIVE starts from anchor 'lighthouse' and expands directed links (e.origin = s.node) round by round; UNION discards already visited nodes and stops cycles cleanly."},
        {"The smallest number of hops", "“Let’s warn the nearby stations first. The shortest route might change the calling order.”",
         "With depth in the recursive row, UNION alone cannot eliminate revisits. Track a path as an array. "
         "On a route A → B, 'A' = ANY(ARRAY['A','B']) is true, so the step rejects going back to A. "
         "For a new node, ARRAY['A','B'] || 'C'::text returns {A,B,C}. Each path keeps its own array.",
         "Show each point reachable from lighthouse and the minimum number of edges to reach it. lighthouse is at distance 0. Exclude disconnected points.",
         "Use ARRAY['lighthouse'::text] in the anchor, NOT e.destination = ANY(trail) in the recursive step, then MIN.",
         {}, "links(origin, destination). The graph has directed edges, cycles, and multiple paths to a node."},
        {"How many ways can a voice get here?", "Oito hears one call twice from different cables. “How many routes carried that voice?”",
         "CYCLE marks rows that revisit a node on the current path and stops expanding them. "
         "After the CTE's closing parenthesis, write CYCLE node SET is_cycle USING trail. is_cycle is Boolean and trail records the visited nodes. "
         "On A → B → A, the second visit to A is marked. In the outer query, WHERE NOT is_cycle removes that row. UNION ALL preserves different paths for counting.",
         "For each reachable point, show the name, minimum distance, and number of simple paths from lighthouse. The anchor represents one zero-length path. Use CYCLE and exclude marked rows.",
         "Add CYCLE node SET is_cycle USING trail after the CTE. Use WHERE NOT is_cycle, MIN, and COUNT in the outer query.", {},
         "links(origin, destination). The graph has directed edges, cycles, and multiple paths to a node."}
    }};
    return distrito;
}
