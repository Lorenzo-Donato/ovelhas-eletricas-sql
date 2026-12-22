#include "campanha/ingles/textos.hpp"

const DistritoIngles& subsoloEmIngles() {
    static constexpr DistritoIngles distrito{{
        {"A mark on the stairs", "“If I make another mistake on the bridge, take me back one step. The bell charge is already right.”",
         "SAVEPOINT marks a position inside a transaction. ROLLBACK TO SAVEPOINT undoes later operations and leaves the transaction open.",
         "In one transaction, set bell to 35. Mark a SAVEPOINT, test 99 on bridge, and go back to the mark. Commit the bell change and keep bridge at 20. Run /check.",
         "Use BEGIN, update the bell, SAVEPOINT trial, test the bridge, ROLLBACK TO trial and COMMIT.",
         "Oito chalks a mark on the stair. She could find the way back with her eyes closed.",
         "panel(circuit, charge). The bell starts at 10 and the bridge starts at 20.", {},
         "In room L you practiced BEGIN, ROLLBACK and COMMIT on the whole panel. Here you add a midpoint inside one transaction: "
         "run BEGIN, set bell to 35, create a SAVEPOINT, test 99 on bridge, roll back to the savepoint with ROLLBACK TO, then COMMIT (use /editor if you prefer to submit the whole script and then /check).",
         "SAVEPOINT creates a rollback mark inside an open transaction: ROLLBACK TO undoes only the bridge=99 rehearsal, leaving bell=35 ready for COMMIT."},
        {"Two chalk marks", "“Keep the bridge as it is after the first change, but let me back up to just before the bell test.”",
         "Multiple savepoints can coexist. Rolling back to the more recent one keeps changes made before it.",
         "In one transaction, mark first_step, set bridge to 45, mark trial and test 99 on bell. Go back to trial, set bell to 35 and commit.",
         "ROLLBACK TO trial comes before the update to 35.", {}, "panel(circuit, charge). The bell starts at 10 and the bridge starts at 20."},
        {"The mark that disappears", "Oito rubs out the inner chalk mark. “The outer one is still there. We can go back farther.”",
         "RELEASE SAVEPOINT removes a mark without committing. Consider BEGIN → SAVEPOINT outer_mark → change A → SAVEPOINT inner_mark → change B → RELEASE SAVEPOINT inner_mark. "
         "Both changes are still pending. ROLLBACK TO outer_mark undoes both. You can then make other changes and use COMMIT to keep only the work that remains.",
         "In one transaction mark milestone, set bell to 35, mark inner_mark and test 99 on bridge. Release inner_mark, roll back to milestone, set only bridge to 50, then commit. bell returns to 10.",
         "Use RELEASE SAVEPOINT inner_mark before ROLLBACK TO milestone.", {},
         "panel(circuit, charge). The bell starts at 10 and the bridge starts at 20."},
        {"The patrol in two steps", "“Pick out the sheep who are awake. Then tell me which sectors are in the patrol and how much charge they have.”",
         "CTE stands for Common Table Expression. WITH name AS (...) names an intermediate result. The next SELECT can read that result in FROM as if it were a table available only in this statement. Here, the first step builds the patrol list, and the second uses it to total the charge per sector. Naming each step makes clear what each row represents and lets you check the patrol before checking the totals. Card 20 in the SQL Notebook has a runnable example.",
         "Use a CTE to select awake sheep. In the outer query, show sector name and total charge for sectors with at least one awake sheep. Ignore sheep without a sector.",
         "In the CTE, select sector_id and charge WHERE awake. In the outer query, JOIN and SUM(charge).",
         "The radio calls out the reserves. There is enough power to play the whole vigil back."},
        {"Two sorting trays", "Cobre puts two cards on the desk. One lists the sheep, the other adds up their charge.",
         "Separate CTEs with commas. A later CTE can read earlier ones.",
         "Use two CTEs. First select awake sheep with a sector, then total their charge by sector. Show name and total charge for sectors with at least 100.",
         "Make a patrol CTE and a totals CTE, then filter the calculated total in WHERE."},
        {}, // Aurora: caso do blecaute em investigacoes.cpp
        {"A queue beneath one moon", "“Each sector wants its own charging line. Can we number the tags and keep one row for each sheep?”",
         "Window functions return a value for every row. PARTITION BY divides the rows into separate queues, and ORDER BY within OVER orders each queue.",
         "For each sheep with a sector, show sector, sheep name and its ROW_NUMBER. Use decreasing charge in each sector, breaking ties by name ascending. The outer row order is free.",
         "Use sh for sheep and sec for sectors. Then use ROW_NUMBER() OVER (PARTITION BY sec.id ORDER BY sh.charge DESC, sh.name).",
         "Nuvem gets first place in the recharge line. She trades with Lua and corrects both tags by hand.", {}, "Window functions / ROW_NUMBER / OVER"},
        {"A shared place in line", "Nuvem has the same charge as another sheep. “We should share the same place when they call the roll.”",
         "DENSE_RANK gives tied rows the same rank and leaves no gaps. ORDER BY inside OVER determines the ties.",
         "Show sector, sheep name and rank by descending charge within that sector. Equal charges share rank. Exclude sheep without a sector.",
         "Use DENSE_RANK and only charge in the window order. Adding the name would break the tie."},
        {}  // Aurora: caso do blecaute em investigacoes.cpp
    }};
    return distrito;
}
