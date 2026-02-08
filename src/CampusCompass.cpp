#include "CampusCompass.h"

#include <string>
#include <iostream>
#include <algorithm>
#include <queue>
#include <set>
#include <sstream>
#include <limits>
#include <tuple>
#include <fstream>

using namespace std;

CampusCompass::CampusCompass() {

}
CampusCompass::~CampusCompass() {
    for(auto &p : records) delete p.second;
    for(auto &p : classMap) delete p.second;
    for(Edge* e : edges) delete e;
}


string trim(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if(a== string::npos) {
        return "";
    }
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

int CampusCompass::DSU::find(int i) {
    if (parent[i] == i) return i;
    return parent[i] = find(parent[i]);
}
void CampusCompass::DSU::unite(int i, int j) {
    int root_i = find(i);
    int root_j = find(j);
    if (root_i != root_j) parent[root_i] = root_j;
}


bool CampusCompass::validName(const string& name) const {
    if(name.empty()) return false;
    for(char c : name) {
        if(!(isalpha((unsigned char)c) || isspace((unsigned char)c))) {
            return false;
        }
    }
    return true;
}

bool CampusCompass::validUFID(const string& ufid) const {
    if(ufid.size() != 8) {
        return false;
    }
    for(char c : ufid) {
        if(!isdigit((unsigned char)c)) {
            return false;
        }
    }
    return true;
}

bool CampusCompass::locationExists(int locID) const {
    return locationNameList.find(locID) != locationNameList.end() || adjacentList.find(locID) != adjacentList.end();
}
bool CampusCompass::validClassCode(const string& classCode) const {
    if(classCode.size() != 7) {
        return false;
    }
    for(int i=0;i<3;i++) {
        if(!isupper((unsigned char)classCode[i])) {
            return false;
        }
    }
    for(int i=3;i<7;i++) {
        if(!isdigit((unsigned char)classCode[i])) {
            return false;
        }
    }
    return true;
}


void CampusCompass::addEdgeInternal(int id1, int id2, const string& name1, const string& name2, int time) {
    pair<int,int> k = (id1 < id2) ? make_pair(id1,id2) : make_pair(id2,id1);
    if(edgeMap.count(k)) return;
    Edge* e = new Edge{id1, id2, time, false};
    edges.insert(e);
    edgeMap[k] = e;
    adjacentList[id1].push_back({id2, e});
    adjacentList[id2].push_back({id1, e});
    if(!name1.empty()) {
        locationNameList[id1] = name1;
    }
    if(!name2.empty()) {
        locationNameList[id2] = name2;
    }
}

bool CampusCompass::ParseCSV(const string &edges_filepath, const string &classes_filepath) {
    ifstream fe(edges_filepath);
    if(!fe.is_open()) return false;
    string line;
    getline(fe, line); 
    while(getline(fe, line)) {
        if(line.empty()) continue;
        stringstream ss(line);
        string s1,s2,sn1,sn2,stime;
        if(!getline(ss, s1, ',')) continue;
        if(!getline(ss, s2, ',')) continue;
        if(!getline(ss, sn1, ',')) continue;
        if(!getline(ss, sn2, ',')) continue;
        if(!getline(ss, stime, ',')) {
            string rest;
            if(getline(ss, rest)) stime = rest;
        }
        s1 = trim(s1); s2 = trim(s2); sn1 = trim(sn1); sn2 = trim(sn2); stime = trim(stime);
        try {
            int id1 = stoi(s1);
            int id2 = stoi(s2);
            int t = stoi(stime);
            addEdgeInternal(id1, id2, sn1, sn2, t);
        } catch(...) {
            continue;
        }
    }
    fe.close();
    ifstream fc(classes_filepath);
    if(!fc.is_open()) {
        return false;
    }
    getline(fc, line); 
    while(getline(fc, line)) {
        if(line.empty()) continue;
        stringstream ss(line);
        string code, locStr, start, end;
        if(!getline(ss, code, ',')) continue;
        if(!getline(ss, locStr, ',')) continue;
        if(!getline(ss, start, ',')) continue;
        if(!getline(ss, end, ',')) continue;
        code = trim(code); locStr = trim(locStr); start = trim(start); end = trim(end);
        try {
            int loc = stoi(locStr);
            if(classMap.count(code) == 0) {
                Class* c = new Class{code, loc, start, end};
                classMap[code] = c;
                if(locationNameList.find(loc) == locationNameList.end()) {
                    locationNameList[loc] = "Class Location Unknown Name";
                }
            }
        } catch(...) {
            continue;
        }
    }
    fc.close();
    return true;
}

int Class::timeToMinutes(const string& timeStr) const {
    if(timeStr.size() != 5 || timeStr[2] != ':') {
        return -1;
    }
    try {
        int h = stoi(timeStr.substr(0,2));
        int m = stoi(timeStr.substr(3,2));
        return h*60 + m;
    } catch(...) { return -1; }
}

string CampusCompass::extractQuotedName(stringstream& ss) {
    ss >> ws;
    if(ss.peek() != '"') {
        return "";
    }
    ss.get(); 
    string name;
    if(!getline(ss, name, '"')) {
        return "";
    }
    name = trim(name);
    if(!validName(name)) {
        return "";
    }
    return name;
}

vector<string> CampusCompass::parseCodes(stringstream& ss, int N) {
    vector<string> codes;
    string token;
    for(int i=0;i<N;i++) {
        if(!(ss >> token)) {
            return {};
        }
        codes.push_back(token);
    }
    string extra;
    if(ss >> extra) {
        return {};
    }
    return codes;
}

void CampusCompass::insertStudent(const string& name, const string& ufid, int residence, const vector<string>& codes) {
    if(!validUFID(ufid) || records.count(ufid)) {
        cout << "unsuccessful" << endl; return;
    }
    if(!validName(name)) {
        cout << "unsuccessful" << endl; return;
    }
    if(codes.empty() || codes.size() > 6) { 
        cout << "unsuccessful" << endl; return; 
    }
    if(!locationExists(residence)) { 
        cout << "unsuccessful" << endl; return; 
    }
    for(const string& code : codes) {
        if(!validClassCode(code)) {
            cout << "unsuccessful" << endl; return; 
            }
        if(classMap.count(code) == 0) { 
            cout << "unsuccessful" << endl; return; 
        }
    }
    set<string> uniq(codes.begin(), codes.end());
    if(uniq.size() != codes.size()) { 
        cout << "unsuccessful" << endl; return; 
    }
    Student* s = new Student{name, ufid, residence, {}};
    for(const string& c : codes) {
        s->enrolledClasses[c] = classMap[c];
    }
    records[ufid] = s;
    cout << "successful" << endl;
}



void CampusCompass::dropClass(const string& ufid, const string& code) {
    if(!validUFID(ufid) || records.count(ufid) == 0) {
        cout << "unsuccessful" << endl; return;
    }
    if(!validClassCode(code) || classMap.count(code) == 0) {
        cout << "unsuccessful" << endl; return;
    }
    Student* s = records[ufid];
    if(s->enrolledClasses.count(code) == 0) {
        cout << "unsuccessful" << endl; return;
    }
    s->enrolledClasses.erase(code);
    if(s->enrolledClasses.empty()) {
        delete s;
        records.erase(ufid);
    }
    cout << "successful" << endl;
}
void CampusCompass::removeStudent(const string& ufid) {
    if(!validUFID(ufid) || records.count(ufid) == 0) {
        cout << "unsuccessful" << endl; return;
    }
    delete records[ufid];
    records.erase(ufid);
    cout << "successful" << endl;
}

void CampusCompass::replaceClass(const string& ufid, const string& oldCode, const string& newCode) {
    if(!validUFID(ufid) || records.count(ufid) == 0) { 
        cout << "unsuccessful" << endl; return; 
    }
    if(!validClassCode(oldCode) || !validClassCode(newCode)) { 
        cout << "unsuccessful" << endl; return; 
    }
    if(classMap.count(newCode) == 0) { 
        cout << "unsuccessful" << endl; return; 
    }
    Student* s = records[ufid];
    if(s->enrolledClasses.count(oldCode) == 0) { 
        cout << "unsuccessful" << endl; return; 
    }
    if(s->enrolledClasses.count(newCode) != 0) { 
        cout << "unsuccessful" << endl; return;
    }
    s->enrolledClasses.erase(oldCode);
    s->enrolledClasses[newCode] = classMap[newCode];
    cout << "successful" << endl;
}



void CampusCompass::removeClass(const string& code) {
    if(!validClassCode(code)) { cout << 0 << endl; return; }
    int count = 0;
    vector<string> toDelete;
    for(auto &p : records) {
        Student* s = p.second;
        if(s->enrolledClasses.count(code)) {
            s->enrolledClasses.erase(code);
            count++;
            if(s->enrolledClasses.empty()) {
                toDelete.push_back(p.first);
            }
        }
    }
    for(const string &u : toDelete) {
        delete records[u];
        records.erase(u);
    }
    if(classMap.count(code)) {
        delete classMap[code];
        classMap.erase(code);
    }
    cout << count << endl;
}

void CampusCompass::toggleEdgesClosure(const vector<pair<int,int>>& edgePairs) {
    for(auto p : edgePairs) {
        pair<int,int> k = (p.first < p.second) ? p : make_pair(p.second, p.first);
        if(edgeMap.count(k)) {
            edgeMap[k]->isClosed = !edgeMap[k]->isClosed;
        }
    }
    cout << "successful" << endl;
}

void CampusCompass::checkEdgeStatus(int locX, int locY) const {
    pair<int,int> k = (locX < locY) ? make_pair(locX, locY) : make_pair(locY, locX);
    if(edgeMap.count(k) == 0) { 
        cout << "DNE" << endl; return; 
    }
    cout << (edgeMap.at(k)->isClosed ? "closed" : "open") << endl;
}

pair<int, map<int,int>> CampusCompass::dijkstraAlgo(int startID, int endID) const {
    map<int,int> dist;
    map<int,int> prev;
    for(auto &entry : adjacentList) {
        dist[entry.first] = numeric_limits<int>::max();
        prev[entry.first] = -1;
    }
    if(dist.find(startID) == dist.end() || dist.find(endID) == dist.end()) {
        return {-1, prev};
    }
    using PII = pair<int,int>;
    priority_queue<PII, vector<PII>, greater<PII>> pq;
    dist[startID] = 0;
    pq.push({0, startID});
    while(!pq.empty()) {
        auto [d,u] = pq.top(); pq.pop();
        if(d > dist[u]) continue;
        if(u == endID) break;
        for(auto &pr : adjacentList.at(u)) {
            int v = pr.first; Edge* e = pr.second;
            if(e->isClosed) continue;
            int nd = d + e->time;
            if(nd < dist[v]) {
                dist[v] = nd;
                prev[v] = u;
                pq.push({nd, v});
            }
        }
    }
    if(dist[endID] == numeric_limits<int>::max()) {
        return {-1, prev};
    }
    return {dist[endID], prev};
}

vector<int> CampusCompass::reconstructPath(int startID, int endID, const map<int,int>& previous) const {
    vector<int> path;
    if(previous.empty()) {
        return path;
    }
    int cur = endID;
    while(cur != -1) {
        path.push_back(cur);
        if(cur == startID) break;
        auto it = previous.find(cur);
        if(it == previous.end()) break;
        cur = it->second;
    }
    reverse(path.begin(), path.end());
    if(path.empty() || path.front() != startID || path.back() != endID) {
        return {};
    }
    return path;
}



void CampusCompass::isConnected(int locX, int locY) const {
    if(!locationExists(locX) || !locationExists(locY)) { 
        cout << "unsuccessful" << endl; return; 
    }
    if(locX == locY) { 
        cout << "successful" << endl; return; 
    }
    queue<int> q; unordered_map<int,bool> vis;
    q.push(locX); vis[locX] = true;
    bool found = false;
    while(!q.empty()) {
        int u = q.front(); q.pop();
        if(adjacentList.find(u) == adjacentList.end()) continue;
        for(auto &pr : adjacentList.at(u)) {
            int v = pr.first; Edge* e = pr.second;
            if(e->isClosed) continue;
            if(vis[v]) continue;
            if(v == locY) { 
                found = true; 
                break; 
            }
            vis[v] = true; q.push(v);
        }
        if(found) break;
    }
    cout << (found ? "successful" : "unsuccessful") << endl;
}


void CampusCompass::printStudentZone(const string& ufid) const {
    if(records.count(ufid) == 0) { 
        cout << "unsuccessful" << endl; return; 
    }
    const Student* s = records.at(ufid);
    int cost = calcZoneCost(s);
    cout << "Student Zone Cost For " << s->name << ": " << cost << endl;
}


int CampusCompass::calcZoneCost(const Student* student) const {
    int residence = student->residenceID;
    set<int> nodesIncluded;
    set<pair<int,int>> edgePairs;
    for(auto &p : student->enrolledClasses) {
        int loc = p.second->locationID;
        auto res = dijkstraAlgo(residence, loc);
        if(res.first == -1) continue;
        vector<int> path = reconstructPath(residence, loc, res.second);
        for(int node : path) {
            nodesIncluded.insert(node);
        }
        for(size_t i=0;i+1<path.size();++i) {
            int a = path[i], b = path[i+1];
            edgePairs.insert((a < b) ? make_pair(a,b) : make_pair(b,a));
        }
    }
    if(nodesIncluded.empty()) {
        return 0; 
    }
    vector<Edge*> subEdges;
    for(auto &pr : edgePairs) {
        if(edgeMap.count(pr)) {
            Edge* e = edgeMap.at(pr);
            if(!e->isClosed) {
                subEdges.push_back(e);
            }
        }
    }
    vector<Edge*> edgesSorted = subEdges;
    sort(edgesSorted.begin(), edgesSorted.end(), [](Edge* a, Edge* b){ return a->time < b->time; });
    DSU dsu;
    for(int node : nodesIncluded) {
        dsu.parent[node] = node;
    }
    int total = 0;
    for(Edge* e : edgesSorted) {
        int a = dsu.find(e->id1), b = dsu.find(e->id2);
        if(a != b) {
            dsu.unite(a,b);
            total += e->time;
        }
    }
    return total;
}


void CampusCompass::verifySchedule(const string& ufid) const {
    if(records.count(ufid) == 0) { 
        cout << "unsuccessful" << endl; return; 
    }
    const Student* s = records.at(ufid);
    if(s->enrolledClasses.size() <= 1) { 
        cout << "unsuccessful" << endl; return; 
    }
    vector<Class*> cls;
    for(auto &p : s->enrolledClasses) cls.push_back(p.second);
    sort(cls.begin(), cls.end(), [](Class* a, Class* b) {
        int ta = a->timeToMinutes(a->startTime);
        int tb = b->timeToMinutes(b->startTime);
        return ta < tb;
    });
    cout << "Schedule Check for " << s->name << ":" << endl;
    for(size_t i=0;i+1<cls.size();++i) {
        Class* A = cls[i];
        Class* B = cls[i+1];
        int endA = A->timeToMinutes(A->endTime);
        int startB = B->timeToMinutes(B->startTime);
        int gap = startB - endA;
        auto res = dijkstraAlgo(A->locationID, B->locationID);
        int travel = res.first;
        string message;
        if(travel == -1 || travel > gap) {
            message = "\"Cannot make it!\"";
        } else { message = "\"Can make it!\"";
        }
        cout << A->classCode << " - " << B->classCode << " " << message << endl;
    }
}

void CampusCompass::printShortestEdge(const string& ufid) const {
    if(records.count(ufid) == 0) { 
        cout << "unsuccessful" << endl; return; 
    }
    const Student* s = records.at(ufid);
    cout << "Name: " << s->name << endl;
    vector<string> codes;
    for(auto &p : s->enrolledClasses) {
        codes.push_back(p.first);
    }
    sort(codes.begin(), codes.end());
    for(const string &code : codes) {
        int loc = s->enrolledClasses.at(code)->locationID;
        auto res = dijkstraAlgo(s->residenceID, loc);
        cout << code << " | Total Time: " << res.first << endl;
    }
}

bool CampusCompass::ParseCommand(const string &command) {
    stringstream ss(command);
    string cmd;
    if(!(ss >> cmd)) { 
        cout << "unsuccessful" << endl; 
        return false; 
    }
    if(cmd == "insert") {
        string name = extractQuotedName(ss);
        string ufid;
        int residence;
        int N;
        if(name.empty() || !(ss >> ufid >> residence >> N) || N < 1 || N > 6) { 
            cout << "unsuccessful" << endl; 
            return false; 
        }
        vector<string> codes = parseCodes(ss, N);
        if(codes.size() != (size_t)N) { 
            cout << "unsuccessful" << endl; 
            return false; 
        }
        insertStudent(name, ufid, residence, codes);
        return true;
    } else if(cmd == "remove") {
        string ufid; if(!(ss >> ufid)) { 
            cout << "unsuccessful" << endl; 
            return false; 
        }
        string extra; if(ss >> extra) { 
            cout << "unsuccessful" << endl; 
            return false; 
        }
        removeStudent(ufid);
        return true;
    } else if(cmd == "dropClass") {
        string ufid, code; if(!(ss >> ufid >> code)) { 
            cout << "unsuccessful" << endl; 
            return false; 
        }
        dropClass(ufid, code); 
        return true;
    } else if(cmd == "replaceClass") {
        string ufid, oldc, newc; if(!(ss >> ufid >> oldc >> newc)) { 
            cout << "unsuccessful" << endl; 
            return false; 
        }
        replaceClass(ufid, oldc, newc); return true;
    } else if(cmd == "removeClass") {
        string code; if(!(ss >> code)) { 
            cout << "unsuccessful" << endl; 
            return false; 
        }
        removeClass(code); 
        return true;
    } else if(cmd == "toggleEdgesClosure") {
        int N; if(!(ss >> N) || N < 0) { 
            cout << "unsuccessful" << endl; 
            return false; 
        }
        vector<pair<int,int>> pairs;
        for(int i=0;i<N;i++) {
             int a,b; 
             if(!(ss >> a >> b)) {
                cout << "unsuccessful" << endl; 
                return false; 
            } 
            pairs.push_back({a,b}); 
        }
        toggleEdgesClosure(pairs); 
        return true;
    } else if(cmd == "checkEdgeStatus") {
        int a,b; if(!(ss >> a >> b)) { 
            cout << "unsuccessful" << endl; 
            return false; 
        }
        checkEdgeStatus(a,b); 
        return true;
    } else if(cmd == "isConnected") {
        int a,b; 
        if(!(ss >> a >> b)) {
             cout << "unsuccessful" << endl; 
             return false; 
            }
        isConnected(a,b); 
        return true;
    } else if(cmd == "printShortestEdges") {
        string ufid; 
        if(!(ss >> ufid)) { 
            cout << "unsuccessful" << endl; 
            return false; 
        }
        printShortestEdge(ufid); return true;
    } else if(cmd == "printStudentZone") {
        string ufid; 
        if(!(ss >> ufid)) { 
            cout << "unsuccessful" << endl; 
            return false; 
        }
        printStudentZone(ufid); 
        return true;
    } else if(cmd == "verifySchedule") {
        string ufid; 
        if(!(ss >> ufid)) { 
            cout << "unsuccessful" << endl; 
            return false; 
        }
        verifySchedule(ufid); return true;
    } else {
        cout << "unsuccessful" << endl; return false;
    }
}

