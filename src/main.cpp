#include "r_tree.h"
#include "sequential.h"

#include <iostream>
#include <iomanip>
#include <string>

using namespace std;
using namespace rtree;
using namespace geometry;

enum choices {
    CREATE,
    LOAD,
    INSERT,
    RANGE_QUERY,
    NEAR_QUERY,
    END,
    GENERATE,
    UNDEFINED
};

geometry::point get_point(size_t dimension) {
    vector<int> p(dimension);
    printf("\tzadajte hodnoty reprezentujucich bod v %ld dimenziach:\n", dimension);
    for (size_t i = 0; i < dimension; ++i)
        cin >> p[i];
    return geometry::point(p);
}

void print_choice(string text, int number) {
    printf("\tNa %-30s zadajte %d\n", text.c_str(), number);
}

choices get_choice() {
    //system("clear");
    printf("\n\t%s\n", "Vitajte v textovom rozhrani na testovanie rtree");
    printf("\n");
    print_choice("vytvorenie stromu", CREATE);
    print_choice("nacitanie stromu zo suboru", LOAD);
    print_choice("vlozenie bodu do stromu", INSERT);
    print_choice("rozsahovy dotaz", RANGE_QUERY);
    print_choice("dotaz na najblizsieho suseda", NEAR_QUERY);
    print_choice("generovanie novych dat", GENERATE);
    print_choice("ukoncenie", END);
    printf("\n");

    int choice;
    cin >> choice;
    return (choices) choice;
}

void choice_loop() {
    srand(1);
    std::shared_ptr<Rtree> t;
    size_t dimension = 0;
    while (true) {
        switch (get_choice()) {
            case CREATE: {
                printf("vytvorenie stromu:\n\tzadajte po poradi dimenziu, velkost stranky a naplnenie:\n");
                size_t page_size;
                double fill;
                cin >> dimension >> page_size >> fill;
                t = std::shared_ptr<Rtree>(new Rtree(dimension, page_size, fill));
                t->create_tree();
                break;
            }
            case LOAD: {
                printf("nacitanie stromu:\n");
                t = std::shared_ptr<Rtree>(new Rtree());
                t->load_tree();
                dimension = t->get_dimension();
                break;
            }
            case INSERT: {
                printf("vlozenie do stromu:\n");
                if (!t)
                    printf("strom nebol zatial vytvoreny ani nacitany\n");
                else
                    t->insert(get_point(dimension));
                break;
            }
            case RANGE_QUERY: {
                printf("rozsahovy dotaz:\n\tzadajte dva body definujuce spodny a vrchny bod %ld dimenzionalneho boxu,\n\t"
                       "v ktorom budu hladane body:\n", dimension);
                if (!t)
                    printf("strom nebol zatial vytvoreny ani nacitany\n");
                else {
                    printf("zadajte spodne ohranicenie\n");
                    geometry::point low = get_point(dimension);
                    printf("zadajte horne ohranicenie\n");
                    geometry::point high = get_point(dimension);
                    printf("vysledok:\n");
                    auto result = t->search({low, high});
                    for (const auto &r: result)
                        cout << r << endl;
                    printf("\n");
                }
                break;
            }
            case NEAR_QUERY: {
                printf("dotaz na najblizsieho suseda:\n\tzadajte %ld dimenzionalny bod,\n\t "
                       "ktoreho najblizsi sused bude hladany:\n", dimension);
                if (!t)
                    printf("strom nebol zatial vytvoreny ani nacitany\n");
                else {

                    std::optional<geometry::point> result = t->find_nearest(get_point(dimension));
                    printf("vysledok:\n");
                    if (result.has_value())
                        cout << result.value() << endl;
                    else
                        cout << "Nic nebolo najdene, strom zrejme neobsahuje ziadne body" << endl;
                    printf("\n");
                }
                break;
            }
            case GENERATE: {
                size_t generate_count;
                printf("zadajte pocet generovanych dat: ");
                cin >> generate_count;
                printf("zadajte spodne ohranicenie generovanych dat:\n");
                geometry::point gen_low = get_point(dimension);
                printf("zadajte horne ohranicenie generovanych dat:\n");
                geometry::point gen_high = get_point(dimension);
                printf("Generujem data, podla mnozstva generovanych to moze trvat celkom dlho. Prosim pockajte a neukoncujte program.\n");
                for(size_t i = 0; i < generate_count; i++){
                    std::vector<int> newPoint(0);
                    for(size_t j = 0; j < dimension; j++){
                        newPoint.push_back(rand() % (gen_high[j] - gen_low[j] + 1) + gen_low[j]);
                    }
                    t->insert(newPoint);
                }
                break;
            }
            case END: {
                return;
            }
            default: {
                printf("neznama operacia\n");
            }
        }
        getchar();
        printf("pre pokracovanie stlacte Enter:\n");
        char c = '\0';
        while(c != '\n')
            c = getchar();
    }
}

int main() {

    choice_loop();

    Rtree t;
    t.load_tree();

}
