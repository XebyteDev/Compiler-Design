#include <iostream>
#include <numbers>
#include <regex>
#include <unordered_set>

//extra testcases for personal testing
const std::vector<std::string> testcases={
    "a|bc",
    "ab|c",
    "a*",
    "a*b*c*",
    "a|b",
    "a|b|c|d|e|f|g",
    "ab",
    "abcdefg",
    "(a)",
    "a(b|c)*",
    "ab*",
    "(b|c)*",
    "(a|b)*a(a|b)*",
    "c(a|b)*",
    "((()()((a)()(()()()))b))", //TODO this is the last thing needed to be fixed, I think 🙂
    "((a)()(b))",
    "a|((bc)*d)",
};
std::string output;

enum Type {
    OP,
    IDEN,
    ROOT,
    NONE,
};

struct Node {
    char value;
    Type type;
    std::shared_ptr<Node> left;
    std::shared_ptr<Node> right;
    short precedence;

    Node(char v,
         Type t,
         std::shared_ptr<Node> l = nullptr,
         std::shared_ptr<Node> r = nullptr,
         short p = 0):
        value(v), type(t), left(std::move(l)), right(std::move(r)), precedence(p) {}
};

static std::shared_ptr<Node> postfix(std::string input);
static std::string traverse(std::shared_ptr<Node> root);

    int main() {
        std::string input="ab+c";
        std::cout<<traverse(postfix(input))<<std::endl;


        // try {
        //     for (const auto& input: testcases) {
        //         auto root=postfix(input);
        //         std::cout << traverse(root) << std::endl;
        //         output.clear();
        //     }
        // }catch(std::exception& e) {
        //     std::cerr << e.what() << std::endl;
        // }
     return 0;
    }





     std::shared_ptr<Node> postfix(std::string input) {
        const std::unordered_set operators={'(',')','+','>','*'};
        //intialize the root and current Nodes
        std::shared_ptr<Node> root=std::make_shared<Node>(' ',ROOT,nullptr,nullptr);
        auto current=root;

        for (auto c: input) {
            //declaring a Node and then finding its type using ternary operator
            std::shared_ptr<Node> node=std::make_shared<Node>(c,NONE,nullptr,nullptr);
            operators.contains(c) ? node->type=OP : node->type=IDEN;

            switch (node->type) {
                case OP:
                    switch (c) {
                        case '>':
                            //the only difference between or and concat is precedence
                            node->precedence=2;
                        case '+':
                            node->precedence=1;
                            //TODO: push down the left side of the tree and connect it to the left side of the node and set to current

                            break;
                        case '(':
                            //TODO: recurse until the ending bracket then append the sub-problem to the right
                            break;
                        case ')':
                            //TODO: return the pointer of the root node made by the recursive call
                            break;
                        case '*':
                            //TODO: push down the right side of the tree and insert the closure symbol
                            break;
                        default:
                    }
                    break;
                case IDEN:
                    // 1 symbol case
                    // 2+ symbol case
                    break;
                default:
                    std::cout<<"how did you get here?"<<std::endl;
            }




        }


        //last thing to check every recursive call is to see if the subproblem is completed
        if (root->left && root->right) {
            return root;
        }
        return nullptr;


    }



static std::string traverse(std::shared_ptr<Node> root) {
        //TODO: fix self-appending output 
        if (root->left || root->right) {
            //the tree is left-biased if we are reading the vals we assume left is
            //filled before the right side
            output+=traverse(root->left);
            if (root->right) {
                output+=traverse(root->right);
            }
        }
        return output+=root->value;
    }

