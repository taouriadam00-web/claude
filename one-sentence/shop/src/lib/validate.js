export const required = (value) =>
  value === undefined || value === '' ? 'required' : null;

export const email = (value) =>
  /^\S+@\S+\.\S+$/.test(value) ? null : 'not an email';

export const minLength = (n) => (value) =>
  value.length >= n ? null : `at least ${n} characters`;

export function validate(rules, data) {
  const errors = {};
  for (const [field, checks] of Object.entries(rules)) {
    for (const check of checks) {
      const problem = check(data[field]);
      if (problem) {
        errors[field] = problem;
        break;
      }
    }
  }
  return errors;
}
