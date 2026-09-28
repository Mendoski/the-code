#include <iostream>
struct Node {
  int value;
  Node *next;
};
void push_front(Node *&head, int new_data) {
  Node *new_node = new Node{new_data, head};
  head = new_node;
}
Node *back(Node *head) {
  Node *current = head;
  while (current->next != nullptr) { // walk to the last node
    current = current->next;
  }
  return current; // current is now the last node
}
void push_back(Node *&head, int new_data) {
  Node *n = new Node{new_data, nullptr}; // new node’s "next" is null
  if (head == nullptr) {                 // special case: empty list
    head = n;
    return;
  }
    Node *last = back(head); // find the last node
    last->next = n;          // old last node now points to the new node
}
Node *find(Node *head, int value) {
  Node *current = head;
  while (current != nullptr) {
    if (current->value == value)
      return current; // found it
    current = current->next;
  }
  return nullptr; // not found
}
void print_all(Node *head) {
  Node *current = head;
  while (current != nullptr) {
    std::cout << current->value << " ";
    current = current->next;
  }
}
void delete_list(Node *head) {
  Node *current = head;
  while (current != nullptr) {
    Node *next_node = current->next; // save the next node
    delete current;                  // delete the current node
    current = next_node;             // move to the next node
  }
}
// your code goes here
// assume that prev_node is not null
// this function will not change the head of the list, so we don’t need to pass it by reference
void insert_after(Node *prev_node, int new_data) {
  Node *new_node = new Node{new_data, prev_node->next}; // create a new node
  prev_node->next = new_node; // link the previous node to the new node
}
// assume that next_node is not null and is a valid node in the list
// notice that if next_node is the head of the list, we will insert BEFORE the head
// and thus the head may change. This is why we need to have access to the head by reference.
void insert_before(Node *&head, Node *next_node, int new_data) {
  Node *new_node = new Node{new_data, next_node}; // create a new node
  if (head == next_node) { // special case: inserting before the head
    head = new_node; // update the head to point to the new node
    return;
  }
  Node *previous = head; // start from the head
  while (previous->next != next_node) { // walk to the node before next_node
    previous = previous->next; // move to the next node
  }
  previous->next = new_node; // link the previous node to the new node
}
void delete_node(Node*& head, Node* node_to_delete) { // delete a node from the list
  if (head == nullptr || node_to_delete == nullptr) // if the list is empty or the node to delete is null, do nothing
    return; 
  if (head == node_to_delete) { // special case: deleting the head node
    head = head->next; // update the head to point to the next node
    delete node_to_delete; // delete the old head node
    return;
  }
  Node *previous = head; // start from the head
  while (previous->next != nullptr && previous->next != node_to_delete) { // walk to the node before the node to delete
    previous = previous->next; // move to the next node
  }
  if (previous->next == node_to_delete) { // if we found the node to delete
    previous->next = node_to_delete->next; // link the previous node to the next node, skipping over the node to delete
    delete node_to_delete; // delete the node to delete
  }
}
int main() {
  Node *head = nullptr;
  push_front(head, 4);
  push_front(head, 3);
  push_front(head, 2);
  push_front(head, 1);
  print_all(head);
  std::cout << std::endl;
  push_back(head, 5);
  push_back(head, 6);
  push_back(head, 7);
  print_all(head);
  std::cout << std::endl;
  // insert_after
  std::cout << "-- testing insert_after --- " << std::endl;
  Node *mid_4 = find(head, 4);
  if (mid_4 != nullptr) {
    insert_after(mid_4, 99);
  }
  print_all(head);
  std::cout << std::endl;
  // insert after the last node - this is not a special case, but it is a goodtest 
  Node *last = back(head);
  insert_after(last, 100);
  print_all(head);
  std::cout << std::endl;
  // insert_before
  std::cout << "-- tesing insert_before ---" << std::endl;
  Node *mid_6 = find(head, 6);
  if (mid_6 != nullptr) {
    insert_before(head, mid_6, 88);
  }
  print_all(head);
  std::cout << std::endl;
  // special case: insert before the head
  Node *first = head;
  insert_before(head, first, 77);
  print_all(head);
  std::cout << std::endl;
  // delete_node
  std::cout << "-- testing delete_node ---" << std::endl;
  Node *mid_3 = find(head, 3);
  if (mid_3 != nullptr) {
    delete_node(head, mid_3);
  }
  print_all(head);
  std::cout << std::endl;
  Node *mid_88 = find(head, 88);
  if (mid_88 != nullptr) {
    delete_node(head, mid_88);
  }
  print_all(head);
  std::cout << std::endl;
  Node *mid_77 = find(head, 77);
  if (mid_77 != nullptr) {
    delete_node(head, mid_77);
  }
  print_all(head);
  std::cout << std::endl;
  delete_list(head);
}