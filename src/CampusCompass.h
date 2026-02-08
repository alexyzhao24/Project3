#pragma once
#include <string>
#include <vector>
#include <set>
#include <sstream>
#include <fstream>
#include <map>
#include <utility>
#include <algorithm>
#include <regex>
#include <limits>
#include <queue>
#include <cmath>
#include <unordered_map>

using namespace std;

struct Edge {
    int id1;
    int id2;
    int time;
    bool isClosed;
    pair<int,int> pairKey() const {
        return (id1 < id2) ? make_pair(id1, id2) : make_pair(id2, id1);
    }
};

struct Class {
    string classCode;
    int locationID;
    string startTime;
    string endTime;
    int timeToMinutes(const string& timeStr) const;
};

struct Student {
    string name;
    string ufid;
    int residenceID;
    map<string, Class*> enrolledClasses; 
};

class CampusCompass {
private:
    map<int, vector<pair<int, Edge*>>> adjacentList; 
    map<pair<int,int>, Edge*> edgeMap; 
    map<int, string> locationNameList; 
    set<Edge*> edges; 
    map<string, Student*> records; 
    map<string, Class*> classMap; 
    bool validUFID(const string& ufid) const;
    bool validName(const string& name) const;
    bool validClassCode(const string& classCode) const;
    bool locationExists(int locID) const;
    string extractQuotedName(stringstream& ss);
    vector<string> parseCodes(stringstream& ss, int N);
    pair<int, map<int,int>> dijkstraAlgo(int startID, int endID) const; 
    vector<int> reconstructPath(int startID, int endID, const map<int,int>& previous) const;
    struct DSU {
        unordered_map<int,int> parent;
        int find(int x) {
            if(parent.find(x) == parent.end()) parent[x] = x;
            if(parent[x] == x) return x;
            return parent[x] = find(parent[x]);
        }
        void unite(int a, int b) {
            a = find(a); b = find(b);
            if(a != b) {
                parent[b] = a;
            }
        }
    };
    
    void insertStudent(const string& name, const string& ufid, int residence, const vector<string>& codes);
    void removeStudent(const string& ufid);
    void dropClass(const string& ufid, const string& code);
    void replaceClass(const string& ufid, const string& oldCode, const string& newCode);
    void removeClass(const string& code);
    void toggleEdgesClosure(const vector<pair<int,int>>& edgePairs);
    void checkEdgeStatus(int locX, int locY) const;
    void isConnected(int locX, int locY) const;
    void printShortestEdge(const string& ufid) const;
    int calcZoneCost(const Student* student) const;
    void printStudentZone(const string& ufid) const;
    void verifySchedule(const string& ufid) const;
    static inline string trim(const string &s) {
        size_t a = s.find_first_not_of(" \t\r\n");
        if(a == string::npos) {
            return "";
        }
        size_t b = s.find_last_not_of(" \t\r\n");
        return s.substr(a, b - a + 1);
    }
    void addEdgeInternal(int id1, int id2, const string& name1, const string& name2, int time);
public:
    CampusCompass();
    ~CampusCompass();

    bool ParseCSV(const string &edges_filepath, const string &classes_filepath);
    bool ParseCommand(const string &command);
};