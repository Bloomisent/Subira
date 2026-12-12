mkdir -p build/obj

for f in src/main.cpp src/frontend/isrc/diagnostic.cpp src/frontend/isrc/scope.cpp src/frontend/isrc/ast.cpp src/frontend/isrc/token.cpp src/frontend/isrc/lexer.cpp src/frontend/isrc/parser.cpp; do
    g++ -c "$f" -o "build/obj/$(basename "${f%.cpp}.o")"
done

g++ -o build/Subira build/obj/*.o
