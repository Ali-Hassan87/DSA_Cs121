#include<iostream>
#include<vector>
#include<list>
#include<utility>

class graph {
private:
	std::vector<std::list<std::pair<int, int>>> Graph;
	std::vector<int> vertex;

public:
	// constructor
	graph(int v) {
		vertex.reserve(v);
		Graph.reserve(v);
	}

	// finding index
	int findidx(int v) {
		int i;
		for (i=0; i < vertex.size(); ++i) {
			if (vertex[i] == v)
				return i;
		}
		return -1;
	}

	// Add Vertex
	void addvertexes(int v) {
		if (findidx(v) != -1) {
			throw("vertex already exists!");
		}

		vertex.push_back(v);
		Graph.push_back(std::list<std::pair<int, int>>());
	}

	// Add Edge
	void adding_edges(std::pair<int, int> v, int weight) {
		int x, y, idx1, idx2;
		x = v.first;
		y = v.second;
		idx1 = findidx(x);
		idx2 = findidx(y);
		if (idx1 == -1 || idx2 == -1) {
			throw("vertexes not exists!");
		}

		for (auto edge : Graph[idx1]) {
			if (edge.first == y) {
				throw("edgees already exists!");
			}
		}
		Graph[idx1].push_back({ y, weight });
		Graph[idx2].push_back({ x, weight });
	}

	// finding neighnbors
	void findneighbors(int v) {

		int idx = findidx(v);
		if (idx == -1) {
			throw("vertex not exist!");
		}

		std::cout << "neighbors of " << v << ": ";

		for (auto edge : Graph[idx]) {
			std::cout << edge.first << " ";
		}
		std::cout << std::endl;
	}
};

int main() {

	graph gr(5);
	
	gr.addvertexes(1);
	gr.addvertexes(2);
	gr.addvertexes(3);
	gr.addvertexes(4);
	gr.addvertexes(5);
// ===================
	gr.adding_edges({ 1, 2 }, 10);
	gr.adding_edges({ 1, 3 }, 15);
	gr.adding_edges({ 1, 4 }, 17);
	gr.adding_edges({ 2, 5 }, 40);
//  =============================
	gr.findneighbors(1);
	gr.findneighbors(2);
	gr.findneighbors(5);

	return 0;
}


