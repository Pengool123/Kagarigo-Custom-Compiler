#ifndef PARSETREE_H
#define PARSETREE_H

#include <math.h>
#include <stdlib.h>
#include <stdio.h>

static int prec(char op) {
    switch (op) {
        case '+': case '-': return 1;
        case '*': case '/': return 2;
        case '^': return 3;
        default: return 0;
    }
}

typedef enum {
    NODE_NONE,
    NODE_NUM,
    NODE_OPERATOR
} NodeType;

typedef struct Node{
    NodeType type;
    char op;
    double num;
    struct Node *left, *right;
}Node;

static void free_tree(Node *root) {
    if (root == NULL) return;
    free_tree(root->left);
    free_tree(root->right);
    free(root);
}

static Node *new_node(char op, double num) {
    Node *n = calloc(1, sizeof(*n));
    if (!n) return NULL;
    if (op) {
        n->op = op;
        n->type = NODE_OPERATOR;
    }else {
        n->num = num;
        n->type = NODE_NUM;
    }
    return n;
}

static Node *add_num(Node *root, double num) {
    if (root == NULL) return new_node(0, num);       // first token; NULL if alloc fails

    Node *node = root;
    while (node->right) node = node->right;

    if (!node->op) {                          // previous token was a number: "2 2"
        free_tree(root);
        return NULL;
    }

    Node *n = new_node(0, num);
    if (!n) { free_tree(root); return NULL; }
    node->right = n;
    return root;
}

static Node *add_op(Node *root, char op) {
    if (!root) return NULL;                   // operator with no left operand: "+ 3"

    Node *end = root;
    while (end->right) end = end->right;

    if (end->op) {                            // previous token was an operator: "3 * -"
        free_tree(root);
        return NULL;
    }

    Node *n = new_node(op, 0);
    if (!n) { free_tree(root); return NULL; }

    if (!root->op || prec(op) <= prec(root->op)) {
        n->left = root;
        return n;
    }

    Node *node = root;
    while (node->right->op && prec(node->right->op) < prec(op)) {
        node = node->right;
    }
    n->left = node->right;
    node->right = n;
    return root;
}


//evaluate the tree
static float eval(const Node *n) {
    switch (n->type) {
        case NODE_NUM:
            return n->num;
        case NODE_OPERATOR:
            const float left = eval(n->left);
            const float right = eval(n->right);
            switch (n->op) {
                case '+':
                    return left + right;
                case '-':
                    return left - right;
                case '*':
                    return left * right;
                case '/':
                    return right != 0 ? left / right : 0;
                case '^':
                    return pow(left, right);
                default:
                    return 0;
            }
        default:  return 0;
    }
}

#endif
