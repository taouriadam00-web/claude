const FIELDS = ['name', 'street', 'city', 'zip', 'country'];

export function missingFields(address) {
  return FIELDS.filter((field) => !address[field]);
}

export function label(address) {
  const { name, street, zip, city, country } = address;
  return [name, street, `${zip} ${city}`, country].join('\n');
}
