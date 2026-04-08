const samples = {
    insert: "INSERT INTO users (id, name, age) VALUES (1, 'Kim', 20);",
    selectAll: "SELECT * FROM users;",
    selectColumns: "SELECT name, age FROM users;"
};

const timelineDefinitions = [
    {
        title: "Read SQL File",
        detail: "텍스트 파일에서 SQL 문장을 읽고 공백과 세미콜론을 정리합니다."
    },
    {
        title: "Tokenize",
        detail: "키워드, 식별자, 괄호, 값 토큰으로 나눠 parser 입력 스트림을 만듭니다."
    },
    {
        title: "Parse Statement",
        detail: "문장을 INSERT 또는 SELECT 구조체 형태로 바꿉니다."
    },
    {
        title: "Execute Against CSV",
        detail: "INSERT는 CSV append, SELECT는 full scan 후 projection을 수행합니다."
    }
];

const els = {
    editor: document.getElementById("sql-editor"),
    runSqlButton: document.getElementById("run-sql"),
    seedDbButton: document.getElementById("seed-db"),
    insertDemoButton: document.getElementById("show-insert"),
    selectAllDemoButton: document.getElementById("show-select-all"),
    selectColumnsDemoButton: document.getElementById("show-select-columns"),
    resetButton: document.getElementById("reset-db"),
    tokenList: document.getElementById("token-list"),
    parseCards: document.getElementById("parse-cards"),
    csvBefore: document.getElementById("csv-before"),
    csvAfter: document.getElementById("csv-after"),
    cliOutput: document.getElementById("cli-output"),
    resultGrid: document.getElementById("result-grid"),
    statusText: document.getElementById("status-text"),
    statementTag: document.getElementById("statement-tag"),
    timeline: document.getElementById("timeline"),
    insightList: document.getElementById("insight-list"),
    executionNote: document.getElementById("execution-note"),
    schemaTree: document.getElementById("schema-tree")
};

let database = createDefaultDatabase();
let animationTimer = null;
let isAutorunMode = false;

function createDefaultDatabase() {
    return {
        users: {
            headers: ["id", "name", "age"],
            rows: []
        }
    };
}

function cloneDatabase(db) {
    return JSON.parse(JSON.stringify(db));
}

function splitCommaAware(text) {
    const result = [];
    let current = "";
    let inQuote = false;

    for (let index = 0; index < text.length; index += 1) {
        const ch = text[index];
        const next = text[index + 1];

        if (ch === "'" && inQuote && next === "'") {
            current += "''";
            index += 1;
            continue;
        }

        if (ch === "'") {
            inQuote = !inQuote;
            current += ch;
            continue;
        }

        if (ch === "," && !inQuote) {
            result.push(current.trim());
            current = "";
            continue;
        }

        current += ch;
    }

    if (current.trim().length > 0) {
        result.push(current.trim());
    }

    return result;
}

function decodeSqlValue(raw) {
    const trimmed = raw.trim();
    if (trimmed.startsWith("'") && trimmed.endsWith("'")) {
        return trimmed.slice(1, -1).replace(/''/g, "'");
    }
    return trimmed;
}

function tokenize(sql) {
    const pattern = /'[^']*(?:''[^']*)*'|[A-Za-z_][A-Za-z0-9_]*|\*|[(),;]|\d+|./g;
    const keywordSet = new Set(["INSERT", "INTO", "VALUES", "SELECT", "FROM"]);

    return (sql.match(pattern) || [])
        .map((raw) => raw.trim())
        .filter(Boolean)
        .map((raw) => {
            if (keywordSet.has(raw.toUpperCase())) {
                return { type: "keyword", raw };
            }
            if (/^'.*'$/.test(raw) || /^\d+$/.test(raw)) {
                return { type: "literal", raw };
            }
            if (/^[A-Za-z_][A-Za-z0-9_]*$/.test(raw) || raw === "*") {
                return { type: "identifier", raw };
            }
            return { type: "symbol", raw };
        });
}

function parseSql(sql) {
    const trimmed = sql.trim();

    const insertMatch = trimmed.match(/^INSERT\s+INTO\s+([A-Za-z_][A-Za-z0-9_]*)\s*\((.+?)\)\s*VALUES\s*\((.+)\)\s*;?$/is);
    if (insertMatch) {
        const table = insertMatch[1];
        const columns = splitCommaAware(insertMatch[2]).map((item) => item.trim());
        const values = splitCommaAware(insertMatch[3]).map(decodeSqlValue);

        if (columns.length !== values.length) {
            throw new Error("INSERT의 컬럼 개수와 값 개수가 다릅니다.");
        }

        return {
            type: "INSERT",
            table,
            columns,
            values
        };
    }

    const selectMatch = trimmed.match(/^SELECT\s+(.+?)\s+FROM\s+([A-Za-z_][A-Za-z0-9_]*)\s*;?$/is);
    if (selectMatch) {
        const target = selectMatch[1].trim();
        const table = selectMatch[2];

        return {
            type: "SELECT",
            table,
            selectAll: target === "*",
            columns: target === "*" ? [] : splitCommaAware(target).map((item) => item.trim())
        };
    }

    throw new Error("지원하지 않는 SQL 형식입니다. INSERT 또는 SELECT만 시각화할 수 있습니다.");
}

function formatCsv(table) {
    const lines = [table.headers.join(",")];
    table.rows.forEach((row) => {
        lines.push(table.headers.map((header) => row[header] ?? "").join(","));
    });
    return lines.join("\n");
}

function executeStatement(parsed, db) {
    const nextDb = cloneDatabase(db);
    const table = nextDb[parsed.table];

    if (!table) {
        throw new Error(`table '${parsed.table}' 이 존재하지 않습니다.`);
    }

    if (parsed.type === "INSERT") {
        const row = {};
        table.headers.forEach((header) => {
            row[header] = "";
        });

        parsed.columns.forEach((column, index) => {
            if (!table.headers.includes(column)) {
                throw new Error(`unknown column '${column}' in INSERT.`);
            }

            row[column] = parsed.values[index];
        });

        table.rows.push(row);

        return {
            nextDb,
            cliOutput: `1 row inserted into ${parsed.table}.`,
            note: "헤더 순서를 기준으로 row buffer를 만든 뒤 CSV 파일 끝에 새 레코드를 append 합니다.",
            insights: [
                {
                    title: "Named Column Mapping",
                    body: "INSERT는 입력 컬럼 순서 그대로 저장하지 않고, 헤더에서 컬럼 인덱스를 찾아 row를 재배치합니다."
                },
                {
                    title: "Append-Oriented Storage",
                    body: "현재 구조는 파일 기반 저장소라서 INSERT의 핵심 작업은 마지막 줄 추가입니다."
                }
            ],
            grid: {
                columns: [...table.headers],
                rows: table.rows.map((item) => ({ ...item })),
                emptyText: "아직 저장된 레코드가 없습니다."
            }
        };
    }

    const selectedColumns = parsed.selectAll ? [...table.headers] : parsed.columns;
    selectedColumns.forEach((column) => {
        if (!table.headers.includes(column)) {
            throw new Error(`unknown column '${column}' in SELECT.`);
        }
    });

    const projectedRows = table.rows.map((row) => {
        const nextRow = {};
        selectedColumns.forEach((column) => {
            nextRow[column] = row[column] ?? "";
        });
        return nextRow;
    });

    const headerLine = selectedColumns.join(" | ");
    const rowLines = projectedRows.map((row) => selectedColumns.map((column) => row[column]).join(" | "));
    const cliOutput = [headerLine, ...rowLines, `${projectedRows.length} row(s)`].join("\n");

    return {
        nextDb,
        cliOutput,
        note: parsed.selectAll
            ? "SELECT * 는 헤더 전체를 projection 대상으로 사용합니다."
            : "SELECT col1, col2 는 full scan 후 필요한 컬럼만 뽑아 Result Grid에 표시합니다.",
        insights: [
            {
                title: "Full Scan",
                body: "현재 엔진에는 인덱스가 없어서 SELECT는 CSV를 처음부터 끝까지 읽습니다."
            },
            {
                title: "Projection",
                body: "전체 row를 읽은 뒤 selected column index만 골라서 출력과 Result Grid를 만듭니다."
            }
        ],
        grid: {
            columns: selectedColumns,
            rows: projectedRows,
            emptyText: "SELECT 결과가 비어 있습니다."
        }
    };
}

function renderTimeline(activeStepIndex = -1) {
    els.timeline.innerHTML = "";

    timelineDefinitions.forEach((step, index) => {
        const item = document.createElement("div");
        item.className = "timeline-step";

        if (index < activeStepIndex) {
            item.classList.add("done");
        } else if (index === activeStepIndex) {
            item.classList.add("active");
        }

        item.innerHTML = `
            <small>STEP ${index + 1}</small>
            <strong>${step.title}</strong>
            <p>${step.detail}</p>
        `;
        els.timeline.appendChild(item);
    });
}

function renderTokens(tokens) {
    els.tokenList.innerHTML = "";

    tokens.forEach((token) => {
        const chip = document.createElement("span");
        chip.className = `token ${token.type}`;
        chip.textContent = token.raw;
        els.tokenList.appendChild(chip);
    });
}

function renderParseCards(parsed) {
    const details = [
        { label: "statement", value: parsed.type },
        { label: "table", value: parsed.table }
    ];

    if (parsed.type === "INSERT") {
        details.push({ label: "columns", value: parsed.columns.join(", ") });
        details.push({ label: "values", value: parsed.values.join(", ") });
    } else {
        details.push({ label: "projection", value: parsed.selectAll ? "*" : parsed.columns.join(", ") });
    }

    els.parseCards.innerHTML = `
        <article class="parse-card">
            <div class="parse-card-header">
                <strong>Statement Structure</strong>
                <span class="parse-pill">${parsed.type}</span>
            </div>
            <div class="kv-grid">
                ${details.map((item) => `
                    <div class="kv-item">
                        <span>${item.label}</span>
                        <code>${item.value}</code>
                    </div>
                `).join("")}
            </div>
        </article>
    `;
}

function renderInsights(items) {
    els.insightList.innerHTML = items.map((item) => `
        <article class="insight-card">
            <strong>${item.title}</strong>
            <p>${item.body}</p>
        </article>
    `).join("");
}

function renderCsvViews(beforeDb, afterDb, tableName) {
    const beforeTable = beforeDb[tableName];
    const afterTable = afterDb[tableName];
    els.csvBefore.textContent = beforeTable ? formatCsv(beforeTable) : "(table not found)";
    els.csvAfter.textContent = afterTable ? formatCsv(afterTable) : "(table not found)";
}

function renderResultGrid(grid) {
    if (!grid || !grid.columns || grid.columns.length === 0) {
        els.resultGrid.innerHTML = `<div class="grid-empty">표시할 결과가 없습니다.</div>`;
        return;
    }

    if (!grid.rows || grid.rows.length === 0) {
        els.resultGrid.innerHTML = `
            <table class="result-table">
                <thead>
                    <tr>${grid.columns.map((column) => `<th>${column}</th>`).join("")}</tr>
                </thead>
            </table>
            <div class="grid-empty">${grid.emptyText}</div>
        `;
        return;
    }

    els.resultGrid.innerHTML = `
        <table class="result-table">
            <thead>
                <tr>${grid.columns.map((column) => `<th>${column}</th>`).join("")}</tr>
            </thead>
            <tbody>
                ${grid.rows.map((row) => `
                    <tr>
                        ${grid.columns.map((column) => `<td>${row[column] ?? ""}</td>`).join("")}
                    </tr>
                `).join("")}
            </tbody>
        </table>
    `;
}

function renderSchemaExplorer(db) {
    const tableNames = Object.keys(db);

    els.schemaTree.innerHTML = `
        <div class="tree-root">db</div>
        <div class="tree-block">
            ${tableNames.map((tableName) => {
                const table = db[tableName];
                return `
                    <div class="tree-table">
                        <span>${tableName}.csv</span>
                        <span class="tree-meta">${table.rows.length} row(s)</span>
                    </div>
                    ${table.headers.map((header) => `
                        <div class="tree-column">
                            <span>${header}</span>
                        </div>
                    `).join("")}
                `;
            }).join("")}
        </div>
    `;
}

function setStatus(text, statementType = "idle", error = false) {
    els.statusText.textContent = text;
    els.statementTag.className = "statement-tag";

    if (error) {
        els.statementTag.classList.add("idle");
        els.statementTag.textContent = "ERROR";
        return;
    }

    if (statementType === "INSERT") {
        els.statementTag.classList.add("insert");
        els.statementTag.textContent = "INSERT";
        return;
    }

    if (statementType === "SELECT") {
        els.statementTag.classList.add("select");
        els.statementTag.textContent = "SELECT";
        return;
    }

    els.statementTag.classList.add("idle");
    els.statementTag.textContent = "READY";
}

function clearAnimationTimer() {
    if (animationTimer) {
        window.clearTimeout(animationTimer);
        animationTimer = null;
    }
}

function applyViewportFit() {
    if (!isAutorunMode) {
        return;
    }

    document.body.style.zoom = "1";

    const viewportHeight = window.innerHeight - 8;
    const viewportWidth = window.innerWidth - 8;
    const naturalHeight = document.body.scrollHeight;
    const naturalWidth = document.body.scrollWidth;
    const scale = Math.min(1, viewportHeight / naturalHeight, viewportWidth / naturalWidth);

    document.body.style.zoom = String(scale);
}

function showError(message) {
    clearAnimationTimer();
    renderTimeline(-1);
    els.cliOutput.textContent = message;
    els.cliOutput.classList.add("error-state");
    els.executionNote.textContent = "지원 범위는 INSERT, SELECT *, SELECT column list 입니다.";
    els.tokenList.innerHTML = "";
    els.parseCards.innerHTML = "";
    renderResultGrid(null);
    renderInsights([
        {
            title: "파싱 실패 또는 실행 실패",
            body: "문법이 범위를 벗어났거나 존재하지 않는 테이블/컬럼을 요청했습니다."
        }
    ]);
    setStatus(message, "idle", true);
}

function animateTimeline(parsed) {
    const steps = [
        () => {
            renderTimeline(0);
            setStatus("SQL 파일을 읽고 문장을 정리했습니다.", parsed.type);
        },
        () => {
            renderTimeline(1);
            setStatus("토큰 스트림을 만들었습니다.", parsed.type);
        },
        () => {
            renderTimeline(2);
            setStatus("Statement 구조체로 파싱했습니다.", parsed.type);
        },
        () => {
            renderTimeline(3);
            setStatus("CSV 실행과 결과 렌더링을 마쳤습니다.", parsed.type);
            applyViewportFit();
        }
    ];

    let index = 0;
    const runNext = () => {
        steps[index]();
        index += 1;
        if (index < steps.length) {
            animationTimer = window.setTimeout(runNext, 520);
        }
    };

    runNext();
}

function runVisualization() {
    clearAnimationTimer();
    els.cliOutput.classList.remove("error-state");

    const sql = els.editor.value.trim();
    if (!sql) {
        showError("SQL 문장이 비어 있습니다.");
        return;
    }

    const beforeDb = cloneDatabase(database);

    try {
        const tokens = tokenize(sql);
        const parsed = parseSql(sql);
        const execution = executeStatement(parsed, beforeDb);

        database = execution.nextDb;
        renderSchemaExplorer(database);
        renderTokens(tokens);
        renderParseCards(parsed);
        renderCsvViews(beforeDb, execution.nextDb, parsed.table);
        renderResultGrid(execution.grid);
        els.cliOutput.textContent = execution.cliOutput;
        els.executionNote.textContent = execution.note;
        renderInsights([
            {
                title: "Top-down 흐름",
                body: "에디터의 SQL 문자열이 token stream을 거쳐 statement 구조체로 바뀌고, 마지막에 CSV 파일에 적용됩니다."
            },
            ...execution.insights
        ]);
        animateTimeline(parsed);
        applyViewportFit();
    } catch (error) {
        renderCsvViews(beforeDb, beforeDb, "users");
        renderResultGrid(null);
        showError(error.message);
        applyViewportFit();
    }
}

function resetDatabase() {
    clearAnimationTimer();
    database = createDefaultDatabase();
    renderSchemaExplorer(database);
    renderTimeline(-1);
    renderCsvViews(database, database, "users");
    els.tokenList.innerHTML = "";
    els.parseCards.innerHTML = "";
    els.cliOutput.classList.remove("error-state");
    els.cliOutput.textContent = "아직 실행되지 않았습니다.";
    els.executionNote.textContent = "Run을 누르면 parser와 executor가 순서대로 동작합니다.";
    renderResultGrid({
        columns: database.users.headers,
        rows: database.users.rows,
        emptyText: "아직 저장된 레코드가 없습니다."
    });
    renderInsights([
        {
            title: "Workbench 목적",
            body: "SQL 관리툴처럼 보이지만 실제 목표는 parser와 CSV executor 동작을 시각적으로 설명하는 것입니다."
        },
        {
            title: "저장소 모델",
            body: "CREATE TABLE 없이 users.csv가 이미 존재한다고 가정하고, 이를 테이블처럼 다룹니다."
        }
    ]);
    setStatus("샘플 SQL을 선택하거나 직접 입력한 뒤 실행하세요.");
    applyViewportFit();
}

function seedDatabase() {
    clearAnimationTimer();
    database = {
        users: {
            headers: ["id", "name", "age"],
            rows: [
                { id: "1", name: "Kim", age: "20" },
                { id: "2", name: "Lee", age: "24" }
            ]
        }
    };
    renderSchemaExplorer(database);
    renderTimeline(-1);
    renderCsvViews(database, database, "users");
    renderResultGrid({
        columns: database.users.headers,
        rows: database.users.rows,
        emptyText: "아직 저장된 레코드가 없습니다."
    });
    els.cliOutput.classList.remove("error-state");
    els.cliOutput.textContent = "샘플 데이터가 준비되었습니다.";
    els.executionNote.textContent = "이제 SELECT 샘플을 실행하면 Result Grid와 CLI Output이 같이 채워집니다.";
    renderInsights([
        {
            title: "시연 준비 상태",
            body: "발표 전에는 Seed Rows를 눌러 결과가 바로 보이도록 만드는 편이 낫습니다."
        },
        {
            title: "조회 데모",
            body: "SELECT * 와 SELECT name, age 를 번갈아 실행하면 projection 차이를 설명하기 쉽습니다."
        }
    ]);
    setStatus("샘플 데이터가 users.csv에 채워졌습니다.");
    applyViewportFit();
}

function runInsertDemo() {
    resetDatabase();
    els.editor.value = samples.insert;
    runVisualization();
}

function runSelectAllDemo() {
    seedDatabase();
    els.editor.value = samples.selectAll;
    runVisualization();
}

function runSelectColumnsDemo() {
    seedDatabase();
    els.editor.value = samples.selectColumns;
    runVisualization();
}

function bindEvents() {
    els.runSqlButton.addEventListener("click", runVisualization);
    els.seedDbButton.addEventListener("click", seedDatabase);
    els.insertDemoButton.addEventListener("click", runInsertDemo);
    els.selectAllDemoButton.addEventListener("click", runSelectAllDemo);
    els.selectColumnsDemoButton.addEventListener("click", runSelectColumnsDemo);
    els.resetButton.addEventListener("click", resetDatabase);
    els.editor.addEventListener("keydown", (event) => {
        if (event.key === "Enter" && event.ctrlKey) {
            event.preventDefault();
            runVisualization();
        }
    });
}

function applyQueryParams() {
    const params = new URLSearchParams(window.location.search);
    const sampleKey = params.get("sample");
    const autorun = params.get("autorun");
    const seed = params.get("seed");
    let autorunHandler = null;

    if (seed === "basic") {
        seedDatabase();
    }

    if (sampleKey && samples[sampleKey]) {
        els.editor.value = samples[sampleKey];
        setStatus("URL 파라미터로 샘플 SQL이 선택되었습니다.");
        if (sampleKey === "insert") {
            autorunHandler = runInsertDemo;
        } else if (sampleKey === "selectAll") {
            autorunHandler = runSelectAllDemo;
        } else if (sampleKey === "selectColumns") {
            autorunHandler = runSelectColumnsDemo;
        }
    }

    if (autorun === "1" || autorun === "true") {
        isAutorunMode = true;
        document.body.classList.add("autorun-mode");
        applyViewportFit();
        window.setTimeout(autorunHandler || runVisualization, 160);
    }
}

function init() {
    bindEvents();
    els.editor.value = samples.insert;
    resetDatabase();
    applyQueryParams();
    window.addEventListener("resize", applyViewportFit);
}

init();
