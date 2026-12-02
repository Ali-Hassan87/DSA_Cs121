#include<iostream>

template<typename T>
class set{
	private:
		struct node{
			T val;
			node* left, *right, *parent;
			bool is_H;
			
			node(const T& v, node* p = nullptr): val(v), left(nullptr), right(nullptr), parent(p) {}
				
		};
		
		node* head;
		int n;
		
		// copyconstructor helper function
		void copyconshelper(node* n, node* parent){
			if(n){
				insert(n->val);
				copyconshelper(n->left, n->parent);
				copyconshelper(n->right, n->parent);
			}
		}
		
		//printing values function helpere function
		void printhelper(node *n)const {
			if(n){
				printhelper(n->left);
				std::cout << n->val << " ";
				printhelper(n->right);
			}
		}
		
		
	public:
		//constructor
		set(): head(nullptr), n(0) {}
		
		//copy constructor
		set(const T& other): head(nullptr), n(0){
			copyconshelper(other.head, nullptr);
		}
		
		// insert function
		bool insert(const T& v){
			if(!head){
				head = new node(v);
				++n;
				return true;
			}
			node* temp = head;
			node* newparent = nullptr;
			while(temp){
				if(v == temp->val)
					return false;
				
				newparent = temp;
				if(v < temp->val)
					temp = temp->left;
				else
					temp = temp->right;
			}
			node *newnode = new node(v, newparent);
			if(v < newparent->val)
				newparent->left = newnode;
			else
				newparent->right = newnode;
			
			++n;
			return true;
		}
		
		// print function
		void print() const{
			printhelper(head);
			std::cout << std::endl;
		}
		
		// assignment opearot
		set& operator=(const set& other){
			if(this == &other)
				return *this;
				
			// here clear function bhi call krna he phly saaf krny k liye obj2 ki memory, pr abhi mny clear nhi likha bad mn ghr jakr llikh dun ga
				
			copyconshelper(other.head, nullptr);
			return *this;
		}
		
				
};

int main(){
	
	set<int> s1, s2;
	s1.insert(50);
	s1.insert(20);
	s1.insert(60);
	s1.insert(15);
	s1.insert(5);
	s1.insert(40);
	s1.insert(60);
	s1.insert(90);
	
	s1.print();
	
	s2 = s1;
	
	s2.print();
	
	return 0;
	
	
}
