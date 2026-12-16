(set-logic QF_BV)
(assert (not (and true (= ((_ sign_extend 32) (_ bv40 32)) (_ bv40 64)))))
(check-sat)
