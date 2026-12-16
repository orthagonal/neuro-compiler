(set-logic QF_BV)
(assert (not (and true (= ((_ sign_extend 32) (_ bv7 32)) (_ bv7 64)))))
(check-sat)
