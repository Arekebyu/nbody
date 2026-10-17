#include <cstddef>
#include <vector>

const double G = 6.6743e-11;

struct Body {
  double mass;
  double x;
  double y;
  double z;

  double Force(Body b1, Body b2) {
  };

  Body Merge (Body b1, Body b2) {
  };


};

struct Node {
  Body center;    // functional center of mass
  std::size_t children[8];
};

struct Octtree{
  std::vector<Node> nodes;
  Node head;

  Octtree(std::vector<Node>){
  };

  // Merges bodies
  Body Aggregate(std::size_t){
  };

};



