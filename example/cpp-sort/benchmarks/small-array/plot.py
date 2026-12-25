import sys
from matplotlib import pyplot


if __name__ == '__main__':
    names = []
    values = []

    with open(sys.argv[1]) as fd:
        for line in fd:
            name, *results = line.rstrip().rstrip(',').split(',')
            names.append(name)
            results = list(map(int, results))
            xaxis = list(range(1, len(results) + 1))
            val, = pyplot.plot(xaxis, results)
            values.append(val)

    pyplot.legend(values, names)
    pyplot.title("Sorting std::array<int>")
    pyplot.xlabel("Number of elements to sort")
    pyplot.ylabel("Cycles per element (lower is better)")
    pyplot.show()
