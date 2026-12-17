#include "anova.h"

#include <numeric>
#include <cmath>
#include <limits>


OneWayAnova::OneWayAnova(double alpha) : IMultivariateStat() {
	if (alpha <= 0 || alpha >= 1) throw MathDomainException("alpha выходит за границы диапазона (0;1)");
	this->alpha_ = alpha;
}


AnovaResult OneWayAnova::calculate(const std::vector<std::reference_wrapper<const DataSample>>& samples) const {
	if (samples.size() < 2) throw MathDomainException("Для дисперсионного анализа нужно как минимум 2 выборки");

	AnovaResult res;

	// вектор со средними арифметическими
	std::vector<double> means {};
	// Общее среднее по всем выборкам
	double grandMean = 0.0;
	// подсчёт количества элементов
	int count = 0;
	//вспомогательные переменные
	double sm; int c;

	// подсчёт средних
	for (int i = 0; i < samples.size(); i++) {
		const std::vector<double>& selection = samples[i].get().GetSelection();

		c = static_cast<int>(selection.size());

		if (samples[i].get().GetCachedStat("Mean").has_value()) {
			sm = *samples[i].get().GetCachedStat("Mean");
		}
		else {
			sm = std::accumulate(selection.begin(), selection.end(), 0.0) / c;
			samples[i].get().SetCachedStat("Mean", sm);
		}
		means.push_back(sm);
		grandMean += sm * c;
		count += c;
	}
	grandMean /= count;

	if (count <= samples.size()) throw MathDomainException("Недостаточное число элементов в выборках для расчёта дисперсионного анализа");

	res.dfBetween = static_cast<int>(samples.size()) - 1;
	res.dfWithin = count - static_cast<int>(samples.size());


	// межгрупповая дисперсия
	double MSb = 0.0;
	// внутригрупповая дисперсия
	double MSw = 0.0;

	// подсчёт сумм квадратов
	for (int i = 0; i < samples.size(); i++) {
		const std::vector<double>& selection = samples[i].get().GetSelection();
		c = static_cast<int>(selection.size());
		MSb += c * std::pow(means[i] - grandMean, 2);

		for (int j = 0; j < c; j++) {
			MSw += std::pow(selection[j] - means[i], 2);
		}
	}
	MSb /= res.dfBetween;
	MSw /= res.dfWithin;

	//F-статистика Фишера
	if (MSw == 0.0) {
		if (MSb == 0) res.fStat = 0;
		else {
			res.fStat = std::numeric_limits<double>::infinity();
			res.pValue = 0.0;
			res.isSignificant = true;
			return res;
		}
	}
	else res.fStat = MSb / MSw;
	if (res.fStat <= 0) return res;

	res.pValue = calcPValue(res.dfBetween, res.dfWithin, res.fStat);

	if (res.pValue < alpha_) res.isSignificant = true;
	return res;
}


double OneWayAnova::calcPValue(double dfBetween, double dfWithin, double fStat) const {
	// Поиск p-значения
	// вспомогательный переменные
	double a = dfWithin / 2.0; double b = dfBetween / 2.0;

	bool flag = true;
	double x = dfWithin / (dfWithin + dfBetween * fStat);
	if (x <= 0) {
		return 0.0;
	}
	if (x >= 1) return 1.0;
	if (x >= (a + 1) / (a + b + 2)) {
		x = 1 - x;
		double buf = a;
		a = b;
		b = buf;
		flag = false;
	}

	double front = 1 / a * std::exp(std::lgamma(a + b) - std::lgamma(a) - std::lgamma(b) + a * std::log(x) + b * std::log(1 - x));

	double C = 1;
	double D = 1 - ((a + b) * x) / (a + 1);
	D = (std::abs(D) < TINY) ? 1 / TINY : 1 / D;
	double h = D;
	double q;
	int Mmax = 200;

	// так надо....
	// итерации модифицированного алгоритма Ленца для цепной дроби
	for (int m = 1; m <= Mmax; m++) {
		// расчёт чётного коэффициента
		q = m * (b - m) * x / ((a + 2 * m - 1) * (a + 2 * m));
		D = 1 + q * D;
		D = (std::abs(D) < TINY) ? 1 / TINY : 1 / D;
		C = 1 + q / C;
		if (std::abs(C) < TINY) C = TINY;
		h *= D * C;

		// расчёт нечётного коэффициента
		q = -(a + m) * (a + b + m) * x / ((a + 2 * m) * (a + 2 * m + 1));
		D = 1 + q * D;
		D = (std::abs(D) < TINY) ? 1 / TINY : 1 / D;
		C = 1 + q / C;
		if (std::abs(C) < TINY) C = TINY;
		h *= D * C;

		if (std::abs(D * C - 1) < EPSILON) break;
	}

	if (flag) return front * h;
	else return 1 - front * h;
}