// Campus Navigation App - Algorithms Lab (Project ix)  -- C++17, terminal UI
// Goal: shortest path between campus buildings.
// Algorithms: Dijkstra (main), BFS (fewest hops), Bellman-Ford (comparison).
// Build: g++ -std=c++17 -O2 campus_navigator.cpp -o campus
// UI: colours, boxed menu, ASCII campus map, animated Dijkstra, bar-chart comparison.

#include <algorithm>
#include <chrono>
#include <climits>
#include <iomanip>
#include <iostream>
#include <map>
#include <queue>
#include <set>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>
#ifdef _WIN32
#include <io.h>
#include <windows.h>
#define ISATTY _isatty
#define FILENO _fileno
#else
#include <unistd.h>
#define ISATTY isatty
#define FILENO fileno
#endif
using namespace std;

const int INF = INT_MAX;
struct Edge { int to, w; };

// =====================  UI helpers  =====================
namespace ui {
bool color = false;
enum { NONE, DIM, NODE, SETTLED, ROUTE, START, DEST, ERR, OK, HEAD };
const char* code(int c) {
    switch (c) {
        case DIM: return "\033[90m";   case NODE: return "\033[36m";
        case SETTLED: return "\033[92m"; case ROUTE: return "\033[93;1m";
        case START: return "\033[92;1m"; case DEST: return "\033[91;1m";
        case ERR: return "\033[91m";   case OK: return "\033[92m";
        case HEAD: return "\033[96;1m"; default: return "";
    }
}
string paint(const string& s, int c) { return (color && c) ? code(c) + s + "\033[0m" : s; }
string pad(const string& s, size_t w) { return s.size() >= w ? s : s + string(w - s.size(), ' '); }
void sleepMs(int ms) { this_thread::sleep_for(chrono::milliseconds(ms)); }
void clearHome() { if (color) cout << "\033[H\033[J"; }
void err(const string& m) { cout << "  " << paint("[!] " + m, ERR) << "\n"; }
void ok(const string& m)  { cout << "  " << paint("[ok] " + m, OK) << "\n"; }
void info(const string& m){ cout << "  " << paint("[i] " + m, DIM) << "\n"; }
void box(const vector<string>& lines, int c = HEAD) {
    size_t w = 0; for (auto& l : lines) w = max(w, l.size());
    string bar = "+" + string(w + 2, '-') + "+";
    cout << paint(bar, c) << "\n";
    for (auto& l : lines) cout << paint("|", c) << " " << pad(l, w) << " " << paint("|", c) << "\n";
    cout << paint(bar, c) << "\n";
}
}  // namespace ui

static string trim(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n"); if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n"); return s.substr(a, b - a + 1);
}
static string lower(string s) { for (auto& c : s) c = tolower((unsigned char)c); return s; }

struct Result {
    vector<int> dist, parent, order;  // order = settle order (for animation)
    long long work = 0;
    vector<string> trace;
};

// =====================  Campus graph + algorithms  =====================
class Campus {
public:
    vector<string> names;
    vector<vector<Edge>> adj;
    vector<pair<int,int>> pos;            // map coordinates (col,row)
    unordered_map<string,int> index;

    int find(const string& raw) const {
        auto it = index.find(lower(trim(raw)));
        if (it != index.end()) return it->second;
        // also accept a building number as shown on the map
        string t = trim(raw);
        if (!t.empty() && all_of(t.begin(), t.end(), ::isdigit)) {
            int k = stoi(t) - 1; if (k >= 0 && k < (int)names.size()) return k;
        }
        return -1;
    }
    bool addBuilding(const string& raw, int x = -1, int y = -1, bool quiet = false) {
        string name = trim(raw);
        if (name.empty()) { ui::err("Empty name rejected."); return false; }
        if (find(name) != -1 && !all_of(name.begin(), name.end(), ::isdigit)) {
            if (!quiet) ui::err("Duplicate building \"" + name + "\" ignored.");
            return false;
        }
        int k = names.size();
        if (x < 0) {                      // first free slot on the map lattice
            bool placed = false;
            for (int yy = 0; yy <= 21 && !placed; yy += 3) for (int xx = 0; xx <= 76 && !placed; xx += 22) {
                bool clash = false;
                for (size_t i = 0; i < pos.size(); i++)
                    if (abs(pos[i].second - yy) < 2 && xx < pos[i].first + 22 && pos[i].first < xx + 22) clash = true;
                if (!clash) { x = xx; y = yy; placed = true; }
            }
            if (!placed) { x = (k * 22) % 78; y = (k * 3) % 21; }
        }
        index[lower(name)] = k; names.push_back(name); adj.emplace_back(); pos.push_back({x, y});
        return true;
    }
    bool addPath(const string& a, const string& b, int w, bool quiet = false) {
        int u = find(a), v = find(b);
        if (u == -1 || v == -1) { ui::err("Unknown building. Use a name or number from the list (option 1)."); return false; }
        if (u == v) { ui::err("A path from a building to itself is meaningless."); return false; }
        if (w <= 0) { ui::err("Distance must be a positive number."); return false; }
        for (auto& e : adj[u]) if (e.to == v) {
            if (w < e.w) { e.w = w; for (auto& f : adj[v]) if (f.to == u) f.w = w;
                ui::info("Path already existed; updated to shorter distance " + to_string(w) + " m."); }
            else ui::info("Path already exists at " + to_string(e.w) + " m; kept the shorter one.");
            return true;
        }
        adj[u].push_back({v, w}); adj[v].push_back({u, w});
        (void)quiet; return true;
    }
    int edgeWeight(int u, int v) const { for (auto& e : adj[u]) if (e.to == v) return e.w; return -1; }

    // Dijkstra: O((V+E) log V)
    Result dijkstra(int s, int t, bool verbose) const {
        int n = names.size(); Result r;
        r.dist.assign(n, INF); r.parent.assign(n, -1);
        vector<bool> done(n, false);
        priority_queue<pair<int,int>, vector<pair<int,int>>, greater<>> pq;
        r.dist[s] = 0; pq.push({0, s});
        while (!pq.empty()) {
            auto [d, u] = pq.top(); pq.pop();
            if (done[u]) continue;
            done[u] = true; r.work++; r.order.push_back(u);
            if (verbose) r.trace.push_back("Settle \"" + names[u] + "\" at " + to_string(d) + " m");
            if (u == t) break;
            for (auto& e : adj[u])
                if (!done[e.to] && d + e.w < r.dist[e.to]) {
                    r.dist[e.to] = d + e.w; r.parent[e.to] = u; pq.push({r.dist[e.to], e.to});
                    if (verbose) r.trace.push_back("    relax -> \"" + names[e.to] + "\" = " + to_string(r.dist[e.to]) + " m");
                }
        }
        return r;
    }
    // BFS: O(V+E), fewest hops, ignores distance
    Result bfs(int s, int t) const {
        int n = names.size(); Result r;
        r.dist.assign(n, INF); r.parent.assign(n, -1);
        vector<int> hops(n, -1); queue<int> q; hops[s] = 0; q.push(s);
        while (!q.empty()) {
            int u = q.front(); q.pop(); r.work++;
            if (u == t) break;
            for (auto& e : adj[u]) if (hops[e.to] == -1) { hops[e.to] = hops[u] + 1; r.parent[e.to] = u; q.push(e.to); }
        }
        if (hops[t] != -1) { int tot = 0; for (int v = t; r.parent[v] != -1; v = r.parent[v]) tot += edgeWeight(r.parent[v], v); r.dist[t] = tot; }
        return r;
    }
    // Bellman-Ford: O(V*E)
    Result bellmanFord(int s) const {
        int n = names.size(); Result r;
        r.dist.assign(n, INF); r.parent.assign(n, -1); r.dist[s] = 0;
        for (int i = 0; i < n - 1; i++) {
            bool ch = false;
            for (int u = 0; u < n; u++) { if (r.dist[u] == INF) continue;
                for (auto& e : adj[u]) { r.work++;
                    if (r.dist[u] + e.w < r.dist[e.to]) { r.dist[e.to] = r.dist[u] + e.w; r.parent[e.to] = u; ch = true; } } }
            if (!ch) break;
        }
        return r;
    }
    vector<int> buildPath(const Result& r, int s, int t) const {
        vector<int> p; if (r.dist[t] == INF) return p;
        for (int v = t; v != -1; v = r.parent[v]) p.push_back(v);
        reverse(p.begin(), p.end());
        return (p.empty() || p[0] != s) ? vector<int>{} : p;
    }

    // ---------- ASCII map (orthogonal, aligned layout) ----------
    string labText(int i) const {
        string s = "(" + to_string(i + 1) + ")" + names[i];
        return s.size() > 20 ? s.substr(0, 18) + ".." : s;
    }
    struct Seg { int x1, y1, x2, y2; };

    void drawMap(const set<int>& settled, const vector<int>& route, int s, int t) const {
        const int W = 100;
        int H = 1;
        for (auto& p : pos) H = max(H, p.second + 2);
        struct Cell { char c = ' '; int col = ui::NONE; };
        vector<vector<Cell>> g(H, vector<Cell>(W));
        vector<vector<char>> lab(H, vector<char>(W, 0)), vocc(H, vector<char>(W, 0));
        auto put = [&](int x, int y, char ch, int col) { if (x >= 0 && x < W && y >= 0 && y < H) g[y][x] = {ch, col}; };
        for (int i = 0; i < (int)names.size(); i++)
            for (size_t k = 0; k < labText(i).size(); k++) { int x = pos[i].first + k, y = pos[i].second; if (x < W && y < H) lab[y][x] = 1; }
        auto vfree = [&](int x, int y1, int y2) {
            if (y1 > y2) swap(y1, y2);
            for (int y = y1; y <= y2; y++) if (x < 0 || x >= W || y < 0 || y >= H || vocc[y][x] || lab[y][x]) return false;
            return true;
        };
        // ---- route every edge once (same layout for normal and highlighted drawing)
        map<pair<int,int>, vector<Seg>> routes;
        for (int u = 0; u < (int)names.size(); u++) for (auto& e : adj[u]) if (u < e.to) {
            int a = u, b = e.to; if (pos[a].first > pos[b].first) swap(a, b);       // a = left, b = right
            int ax = pos[a].first, ay = pos[a].second, bx = pos[b].first, by = pos[b].second;
            int aend = ax + (int)labText(a).size() - 1;
            vector<Seg> sg;
            if (ay == by && bx > aend + 1) sg = {{aend + 1, ay, bx - 1, by}};
            else if (bx - aend >= 5) {
                int xv = -1;
                for (int x = bx - 2; x >= aend + 2; x--) if (vfree(x, ay, by)) { xv = x; break; }
                if (xv < 0) xv = bx - 2;
                sg = {{aend + 1, ay, xv, ay}, {xv, ay, xv, by}, {xv, by, bx - 1, by}};
                for (int y = min(ay, by); y <= max(ay, by); y++) vocc[y][xv] = 1;
            } else {
                int xv = bx + 2, blen = (int)labText(b).size();
                for (int x = bx + 2; x < bx + blen - 1; x += 2) if (vfree(x, min(ay, by) + 1, max(ay, by) - 1)) { xv = x; break; }
                if (aend >= xv) { int y1 = min(ay, by) + 1, y2 = max(ay, by) - 1; if (y1 <= y2) sg = {{xv, y1, xv, y2}}; }
                else { int ye = by > ay ? by - 1 : by + 1; sg = {{aend + 1, ay, xv, ay}, {xv, ay, xv, ye}}; }
                for (auto& q : sg) if (q.x1 == q.x2) for (int y = min(q.y1, q.y2); y <= max(q.y1, q.y2); y++) vocc[y][xv] = 1;
            }
            routes[{min(u, e.to), max(u, e.to)}] = sg;
        }
        auto drawSeg = [&](const Seg& q, char hc, char vc, int col, bool isRoute) {
            if (q.y1 == q.y2) for (int x = min(q.x1, q.x2); x <= max(q.x1, q.x2); x++) {
                char o = (x >= 0 && x < W) ? g[q.y1][x].c : ' ';
                put(x, q.y1, (o == '|' || o == '+') ? (isRoute && o == '|' ? '#' : '+') : (o == '#' ? '#' : hc), col);
            } else for (int y = min(q.y1, q.y2); y <= max(q.y1, q.y2); y++) {
                char o = (q.x1 >= 0 && q.x1 < W && y >= 0 && y < H) ? g[y][q.x1].c : ' ';
                put(q.x1, y, (o == '-' || o == '+') ? (isRoute ? '#' : '+') : vc, col);
            }
        };
        set<pair<int,int>> re;
        for (size_t i = 1; i < route.size(); i++) re.insert({min(route[i-1], route[i]), max(route[i-1], route[i])});
        for (auto& kv : routes) if (!re.count(kv.first)) for (auto& q : kv.second) drawSeg(q, '-', '|', ui::DIM, false);
        for (auto& kv : routes) if (re.count(kv.first)) {
            for (auto& q : kv.second) drawSeg(q, '=', '#', ui::ROUTE, true);
            string w = to_string(edgeWeight(kv.first.first, kv.first.second)) + "m";   // distance on the route
            const Seg* best = nullptr; int bl = 0;
            for (auto& q : kv.second) if (q.y1 == q.y2 && abs(q.x2 - q.x1) > bl) { bl = abs(q.x2 - q.x1); best = &q; }
            if (best && bl >= (int)w.size() + 2) {
                int sx = min(best->x1, best->x2) + (bl - (int)w.size()) / 2;
                for (size_t k = 0; k < w.size(); k++) put(sx + k, best->y1, w[k], ui::ROUTE);
            } else for (auto& q : kv.second) if (q.x1 == q.x2) {
                int my = (q.y1 + q.y2) / 2;
                for (size_t k = 0; k < w.size(); k++) put(q.x1 + 2 + k, my, w[k], ui::ROUTE);
                break;
            }
        }
        set<int> onRoute(route.begin(), route.end());
        for (int i = 0; i < (int)names.size(); i++) {
            int col = ui::NODE;
            if (settled.count(i)) col = ui::SETTLED;
            if (onRoute.count(i)) col = ui::ROUTE;
            if (i == s) col = ui::START;
            if (i == t) col = ui::DEST;
            string lb = labText(i);
            for (size_t k = 0; k < lb.size(); k++) put(pos[i].first + k, pos[i].second, lb[k], col);
        }
        for (int y = 0; y < H; y++) {
            int last = W - 1; while (last >= 0 && g[y][last].c == ' ') last--;
            int cur = ui::NONE; cout << "  ";
            for (int x = 0; x <= last; x++) {
                if (ui::color && g[y][x].col != cur) { cout << (g[y][x].col ? ui::code(g[y][x].col) : "\033[0m"); cur = g[y][x].col; }
                cout << g[y][x].c;
            }
            if (ui::color) cout << "\033[0m";
            cout << "\n";
        }
        cout << "  " << ui::paint("(n)", ui::START) << " start   " << ui::paint("(n)", ui::DEST) << " destination   "
             << ui::paint("(n)", ui::SETTLED) << " explored   " << ui::paint("==#", ui::ROUTE) << " route   "
             << ui::paint("--|", ui::DIM) << " path\n";
    }

    void printRoute(const vector<int>& p, const Result& r) const {
        vector<string> L; int total = 0;
        L.push_back("ROUTE  " + names[p.front()] + "  ->  " + names[p.back()]);
        size_t nw = 0; for (int v : p) nw = max(nw, names[v].size());
        for (size_t i = 0; i < p.size(); i++) {
            string l = " " + ui::pad(to_string(i + 1) + ".", 3) + ui::pad(names[p[i]], nw);
            if (i) { int w = edgeWeight(p[i-1], p[i]); total += w; l += "  +" + ui::pad(to_string(w), 3) + " m  (total " + ui::pad(to_string(total), 3) + " m)"; }
            L.push_back(l);
        }
        L.push_back("TOTAL " + to_string(r.dist[p.back()]) + " m   |   " + to_string(p.size() - 1) + " hops   |   " + to_string(r.work) + " buildings settled");
        ui::box(L, ui::ROUTE);
    }

    void loadSample() {
        names.clear(); adj.clear(); pos.clear(); index.clear();
        struct B { const char* n; int x, y; };
        B bs[] = {{"Main Gate",0,9},{"Admin Building",16,3},{"Library",44,0},{"Academic Block A",38,6},
                  {"Academic Block B",62,3},{"Cafeteria",20,12},{"Lab Building",64,9},{"Auditorium",82,12},
                  {"Hostel",14,18},{"Sports Complex",62,18},{"Mosque",44,15},{"Annex (Closed)",80,0}};
        for (auto& b : bs) addBuilding(b.n, b.x, b.y, true);
        struct P { int a, b, w; };
        P ps[] = {{0,1,120},{0,8,300},{1,2,90},{1,3,150},{2,3,60},{2,5,110},{3,4,80},{3,6,200},{4,6,70},{4,7,130},
                  {5,8,140},{5,10,50},{8,9,100},{10,9,90},{7,9,220},{6,7,160}};
        for (auto& p : ps) addPath(names[p.a], names[p.b], p.w, true);
    }
};

// =====================  Interaction  =====================
static bool askTwo(const Campus& c, int& s, int& t) {
    if (c.names.empty()) { ui::err("Campus is empty. Load the sample (7) or add buildings (2)."); return false; }
    string a, b;
    cout << "  From (name or number): "; getline(cin, a);
    cout << "  To   (name or number): "; getline(cin, b);
    if (trim(a).empty() || trim(b).empty()) { ui::err("Empty input. Enter a building name or its number."); return false; }
    s = c.find(a); t = c.find(b);
    if (s == -1 || t == -1) { ui::err("Building not found: \"" + (s == -1 ? trim(a) : trim(b)) + "\". Use option 1 to see the list."); return false; }
    if (s == t) { ui::info("You are already there (0 m)."); return false; }
    return true;
}

static void doShortest(const Campus& c) {
    int s, t; if (!askTwo(c, s, t)) return;
    Result r = c.dijkstra(s, t, true);
    auto p = c.buildPath(r, s, t);
    bool animate = ui::color;
    if (animate) {
        set<int> seen;
        for (int u : r.order) {
            seen.insert(u); ui::clearHome();
            cout << ui::paint("  Dijkstra exploring...", ui::HEAD) << "  settling " << c.names[u] << " at " << r.dist[u] << " m\n\n";
            c.drawMap(seen, {}, s, t); ui::sleepMs(280);
        }
        ui::clearHome();
        c.drawMap(set<int>(r.order.begin(), r.order.end()), p, s, t);
    } else {
        cout << "\n  --- Dijkstra trace ---\n";
        for (auto& l : r.trace) cout << "  " << l << "\n";
        cout << "\n";
        c.drawMap(set<int>(r.order.begin(), r.order.end()), p, s, t);
    }
    cout << "\n";
    if (p.empty()) {
        ui::box({"UNREACHABLE", "\"" + c.names[t] + "\" cannot be reached from \"" + c.names[s] + "\".",
                 "Tip: add a path (option 3) that connects them."}, ui::ERR);
        return;
    }
    c.printRoute(p, r);
}

static void doCompare(const Campus& c) {
    int s, t; if (!askTwo(c, s, t)) return;
    Result d = c.dijkstra(s, t, false), b = c.bfs(s, t), f = c.bellmanFord(s);
    auto pd = c.buildPath(d, s, t), pb = c.buildPath(b, s, t);
    cout << "\n  " << ui::paint("Comparison: " + c.names[s] + " -> " + c.names[t], ui::HEAD) << "\n\n";
    cout << "  " << ui::pad("Algorithm", 14) << ui::pad("Distance", 13) << ui::pad("Hops", 6) << ui::pad("Work", 7) << "Effort\n  " << string(70, '-') << "\n";
    long long mx = max({d.work, b.work, f.work, 1LL});
    auto row = [&](const string& name, const Result& r, long long dist, int hops, const string& cx) {
        string ds = dist == INF ? "unreachable" : to_string(dist) + " m";
        string bar(max<long long>(1, r.work * 28 / mx), '#');
        cout << "  " << ui::pad(name, 14) << ui::pad(ds, 13) << ui::pad(dist == INF ? "-" : to_string(hops), 6)
             << ui::pad(to_string(r.work), 7) << ui::paint(bar, name == "Dijkstra" ? ui::OK : ui::NODE) << "\n"
             << "  " << ui::paint(ui::pad(cx, 14), ui::DIM) << "\n";
    };
    row("Dijkstra", d, d.dist[t], (int)pd.size() - 1, "O((V+E)logV)");
    row("BFS", b, b.dist[t], (int)pb.size() - 1, "O(V+E)");
    row("Bellman-Ford", f, f.dist[t], (int)pd.size() - 1, "O(V*E)");
    cout << "\n";
    if (pd.empty()) { ui::box({"Every algorithm agrees: the destination is unreachable."}, ui::ERR); return; }
    vector<string> L;
    auto fmt = [&](const vector<int>& p) { string x; for (size_t i = 0; i < p.size(); i++) x += (i ? " > " : "") + c.names[p[i]]; return x; };
    L.push_back("Dijkstra route: " + fmt(pd));
    L.push_back("BFS route     : " + fmt(pb));
    L.push_back("");
    if (b.dist[t] > d.dist[t]) L.push_back("BFS used fewer hops but is " + to_string(b.dist[t] - d.dist[t]) + " m longer: it ignores distances.");
    else L.push_back("BFS matched Dijkstra here, but only by luck on a weighted map.");
    L.push_back("Bellman-Ford is also optimal, but does more work: O(V*E) vs O((V+E)logV).");
    ui::box(L, ui::HEAD);
}

static int readInt(const string& prompt) {
    while (true) {
        cout << prompt; string s; if (!getline(cin, s)) exit(0);
        s = trim(s);
        try { size_t pos; int v = stoi(s, &pos); if (pos == s.size()) return v; } catch (...) {}
        ui::err("Please enter a whole number.");
    }
}

static void showMenu() {
    ui::box({"CAMPUS NAVIGATOR  -  shortest walk between buildings",
             "",
             "1  List buildings & paths      5  Compare algorithms",
             "2  Add building                6  Show campus map",
             "3  Add path                    7  Reload sample campus",
             "4  Find shortest route         8  Toggle colours/animation",
             "0  Exit"}, ui::HEAD);
}

int main() {
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE); DWORD m = 0;
    if (GetConsoleMode(h, &m)) SetConsoleMode(h, m | 0x0004);   // enable ANSI colours
#endif
    ui::color = ISATTY(FILENO(stdout));
    Campus c; c.loadSample();
    if (ui::color) ui::clearHome();
    ui::ok("Sample campus loaded: " + to_string(c.names.size()) + " buildings. The Annex is disconnected on purpose (unreachable demo).");
    c.drawMap({}, {}, -1, -1);
    while (true) {
        cout << "\n"; showMenu();
        int ch = readInt("  Choice > ");
        cout << "\n";
        if (ch == 0) break;
        if (ch == 1) {
            if (c.names.empty()) { ui::info("Campus is empty."); continue; }
            for (size_t i = 0; i < c.names.size(); i++) {
                cout << "  " << ui::paint(ui::pad(to_string(i + 1), 3), ui::NODE) << ui::pad(c.names[i], 28);
                if (c.adj[i].empty()) cout << ui::paint("(no connections)", ui::ERR);
                for (auto& e : c.adj[i]) cout << ui::paint("[" + c.names[e.to] + " " + to_string(e.w) + "m] ", ui::DIM);
                cout << "\n";
            }
        } else if (ch == 2) {
            string n; cout << "  Building name: "; getline(cin, n);
            if (c.addBuilding(n)) ui::ok("Added as building " + to_string(c.names.size()) + ". Connect it with option 3.");
        } else if (ch == 3) {
            string a, b; cout << "  Building 1 (name or number): "; getline(cin, a);
            cout << "  Building 2 (name or number): "; getline(cin, b);
            int w = readInt("  Distance (m): ");
            if (c.addPath(a, b, w)) ui::ok("Path saved.");
        } else if (ch == 4) doShortest(c);
        else if (ch == 5) doCompare(c);
        else if (ch == 6) c.drawMap({}, {}, -1, -1);
        else if (ch == 7) { c.loadSample(); ui::ok("Sample campus reloaded."); }
        else if (ch == 8) { ui::color = !ui::color; ui::ok(string("Colours/animation ") + (ui::color ? "ON" : "OFF")); }
        else ui::err("Invalid option. Choose a number from the menu.");
    }
    cout << "Goodbye!\n";
}
