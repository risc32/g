#include <iostream>
#include "src/back/gvm/gvm.cpp"
#include <fstream>

using namespace gvmc;

int main(){
    std::ofstream f("test.asm");

    auto g = gvm::Graph(x64, f);

    auto func = g.function("main");

    // Две независимые переменные
    func->body.var_decl(&gvm::Int64, "a");
    func->body.var_decl(&gvm::Int64, "b");

    // Присваиваем значения
    func->body.assign(func->body.var("a"), gvm::num(10, &gvm::Int64));
    func->body.assign(func->body.var("b"), gvm::num(20, &gvm::Int64));

    // Возвращаем "a"
    func->body._return(func->body.var("a"));

    g.compile();

    // auto func = g.function("main");
    //
    // auto t = func->body.Struct("Test",
    //     {
    //         gvm::Body::field("i1", &gvm::Int),
    //         gvm::Body::field("i32", &gvm::Int64),
    //         gvm::Body::field("i1121", &gvm::Char),
    //         gvm::Body::field("testerer", &gvm::Byte),
    //     }
    // );
    //
    // func->body.var_decl(&t, "44", gvm::Graph::instance(&t));
    // func->body.var_decl(&gvm::Int, "i"/*, gvm::Graph::instance(&gvm::Int64)*/);
    // func->body.assign(func->body.var("44"), gvm::Graph::instance(&t));
    // func->body.assign(func->body.var("i"), gvm::num(992));
    // //g.var_decl(&t, "gggg22g", gvm::Graph::instance(&t));
    //
    // func->body._return(func->body.var("i"));

    //g.compile();
}
