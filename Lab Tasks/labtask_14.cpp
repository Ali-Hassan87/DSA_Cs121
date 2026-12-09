#include<iostream>
#include<map>
#include<set>
#include<string>

// Ali Hassan --- M.Zain Javed

// Question no 1
 int main(){
 		
 	
 	
// Question no 1	
//  	std::map<int,int> m;
//  	int n,i;
//  	std::cout<<"enter total students";
//  	std::cin>>n;
//  	std::cout<<"enter card numbers of student";
//  	for(i=0;i<n;i++){
//  		int x;
//  		std::cin>>x;
//  		m[x];
//	  }
//	  std::cout<<m.size()<<std::endl;
//	  std::map<int,int>::iterator it;
//	  it=m.begin();
//	  while(it!=m.end()){
//	  	std::cout<<it->first<<' ';
//	  	++it;
//	  }
//  }
  
  // =================================================================
  
// Question no 2
	int n,i, temp = 0;
	std::cout<<"enter total tickets";
	std::cin>>n;
 	
 	std::set<int>s;
 	std::set<int>::iterator it;
 	for(i=0;i<n;i++){
 	    int x;
 	    std::cin >> x;
 	    s.insert(x);
 	    
 	    std::set<int>::iterator it;
 	    it = s.begin();
 	    while(it!= s.end()){
 	    	if(x == *it)
 	    	temp = x;
 	    	std::cout << temp;
 	    	
		 }
 	    
 }
 	// ======================================================================
 	
// Question no 3
//	std::map<std::string ,int> m;
//	std::string s="apple banana apple mango banana apple kiwi\n";
//	std::string word="";
//	int i;
//	for(i=0;i<s.length();i++){
//		if(s[i]!=' ' && s[i] != '\n'){
//			if(word.length()<=20)
//				word.push_back(s[i]);
//		}
//		else{
//			m[word]=m[word]+1;
//			word="";
//		}
//	}
//		std::map<std::string ,int>::iterator it;
//		it=m.begin();
//		while(it!=m.end()){
//			std::cout<<it->first<<" "<<it->second<<std::endl;
//			++it;
//		}
		
	// Question nbo 4
//	std::map<int , int> m;
//	int n1, n2;
//	std::cout << "Enter total number of ids of Alis List."<<std::endl;
//	std::cin >> n1;
//	std::cout << "Enter total number of ids of Sara List."<<std::endl;
//	std::cin >> n2;
//	
//	std::cout << "Enetr IDs of Ali List\n";
//	for(int i=0; i<n1; ++i){
//		int x;
//		std::cin >> x;
//		m[x] = m[x] + 1;
//	}
//	std::cout << "Enetr IDs of Sara List\n";
//	for(int i=0; i<n2; ++i){
//		int x;
//		std::cin >> x;
//		m[x] = m[x] + 1;
//	}
//	
//	std::map<int , int>::iterator it;
//	it = m.begin();
//	while(it != m.end()){
//		if(it->second > 1)
//			std::cout << it->first << " ";
//		++it;
//	}
	
// Question no 5
//	std::map<std::string , int> m;
//	int n;
//	std::cout<<"enter totals:";
//	std::cin>>n;
//	std::string word="";
//	int i;
//	for(i=0;i<n;i++){
//		std::cin >> word;
//			m[word]=m[word]+1;
//}
//	std::map<std::string , int>::iterator it;
//	it = m.begin();
//	int max = it->second;
//	while(it != m.end()){
//		if(it->second > max)
//			max = it->second;
//		++it;
//	}
//	it = m.begin();
//	while(it != m.end()){
//		if(it->second == max){
//			std::cout<<it->first<<" "<<it->second;
//			break;}
//			else{
//				++it;
//			}
//	}	
	
}
  
